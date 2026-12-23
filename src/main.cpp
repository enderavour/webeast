#include "include/config.hpp"
#include "include/http.hpp"
#include "include/router.hpp"
#include "include/server.hpp"
#include "include/static.hpp"
#include "include/defaults.hpp"
#include "include/logger.hpp"
#include "include/orm/orm.hpp"
#include "include/security/password.hpp"
#include "models/create.hpp"
#include "models/products.hpp"
#include "models/categories.hpp"
#include "services/include/cart_items.hpp"
#include "services/include/carts.hpp"
#include "services/include/product.hpp"
#include "services/include/categories.hpp"
#include "services/include/user.hpp"
#include "include/jwt_service.hpp"
#include "include/auth_middleware.hpp"
#include "mocks/categories.hpp"
#include "include/dberror.hpp"
#include "include/validation.hpp"
#include <dotenv.h>
#include <sodium.h>
#include <format>
#include <limits>

#include <chrono>
#include <string>

static conf::config_opts CONFIG_OPTS = defaults::CONFIG.get_config_opts();

int32_t main()
{
    sv::server server("127.0.0.1", 8080);

    orm::database db(defaults::DB_PATH);
    models::create_all_tables(db); 

    product_service _product_service(db);
    category_service _categ_service(db);
    carts_service _cart_service(db);
    cart_items_service _cart_items_service(db);
    user_service _user_service(db);

    dotenv denv("../.env");
    const std::string jwt_secret = denv.get("JWT_SECRET", "");

    if (jwt_secret.empty())
    {
        LOG_ERROR("JWT_SECRET variable is not set. Add it to .env");
        return 1;
    }

    if (sodium_init() < 0)
    {
        LOG_ERROR("Could not initialize libsodium");
        std::exit(-1);
    }

    jwt_service jwt(jwt_secret);
    auth_middleware auth(jwt);

    auto existing_categories = _categ_service.get_all();

    if (!existing_categories)
    {
        LOG_ERROR("Could not load categories from database");
        return 1;
    }

    if (existing_categories->empty())
    {
        for (const categories &category: generate_mock_categories())
        {
            auto result = _categ_service.create(category);

            if (!result)
            {
                LOG_ERROR("Could not create initial category");
                return 1;
            }
        }
    }

    rt::router router;
    server.include_router(router);

    // Timing Middleware
    server.use([](auto &req, auto &res, auto next)
    {
        auto t1 = std::chrono::high_resolution_clock::now();
        next();
        auto t2 = std::chrono::high_resolution_clock::now();

        auto ms = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();

        LOG_INFO(std::format("Time elapsed for request: {} us", ms));
    });

    // JWT middleware
    server.use(auth_middleware{auth});

    // Login
    server.post("/api/auth/login", [&_user_service, &jwt](
        const http::request<nlohmann::json>& request,
        http::response_builder<nlohmann::json>& response
    ){
        const auto &body = request.body;

        if (
            !validation::has_string(body, "email") ||
            !validation::has_string(body, "password")
        )
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", "Email and password are required"}
            });
            return;
        }

        auto user_result = _user_service.get_by_email(
            body["email"].get<std::string>()
        );

        if (!user_result)
        {
            handle_db_error(response, user_result.error());
            return;
        }

        if (!*user_result)
        {
            response.set_status_code(http::http_status::Unauthorized);
            response.set_body({
                {"status", "error"},
                {"message", "Invalid email or password"}
            });
            return;
        }

        const auto &user = **user_result;

        if (!security::verify_password(
            body["password"].get<std::string>(),
            user.password_hash
        ))
        {
            response.set_status_code(http::http_status::Unauthorized);
            response.set_body({
                {"status", "error"},
                {"message", "Invalid email or password"}
            });
            return;
        }

        const std::string token = jwt.create_token(user.id);

        response.set_status_code(http::http_status::Ok);
        response.set_header("Content-Type", "application/json");

        response.set_body({
            {"access_token", token},
            {"token_type", "Bearer"}
        });
    });

    // Register
    server.post("/api/auth/register", [&_user_service](
        const http::request<nlohmann::json>& request,
        http::response_builder<nlohmann::json>& response
    ) {
        const auto& body = request.body;

        if (
            !validation::has_string(body, "email") ||
            !validation::has_string(body, "password") ||
            !validation::has_string(body, "first_name") ||
            !validation::has_string(body, "last_name")
        )
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", "Invalid registration data"}
            });
            return;
        }

        const std::string email = body["email"];
        const std::string password = body["password"];
        const std::string first_name = body["first_name"];
        const std::string last_name = body["last_name"];

        if (email.empty() || password.empty() ||
            first_name.empty() || last_name.empty())
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", "Fields cannot be empty"}
            });
            return;
        }

        auto existing_user = _user_service.get_by_email(email);

        if (!existing_user)
        {
            handle_db_error(response, existing_user.error());
            return;
        }

        if (*existing_user)
        {
            response.set_status_code(http::http_status::Conflict);
            response.set_body({
                {"status", "error"},
                {"message", "User with this email already exists"}
            });
            return;
        }

        users user{};
        user.email = email;
        user.password_hash = security::hash_password(password);
        user.first_name = first_name;
        user.last_name = last_name;
        user.role = static_cast<int32_t>(users_roles::User);

        auto creation_status = _user_service.create(user);
        if (!creation_status)
        {
            handle_db_error(response, creation_status.error());
            return;
        }

        response.set_status_code(http::http_status::Created);
        response.set_header("Content-Type", "application/json");
        response.set_body({
            {"status", "ok"},
            {"message", "User successfully registered"}
        });
    });

    // Products
    server.get("/api/products",
        [&_product_service](
            const http::request<nlohmann::json>& request,
            http::response_builder<nlohmann::json>& response
        )
        {
            auto products = _product_service.get_all();

            if (!products)
            {
                handle_db_error(response, products.error());
                return;
            }

            nlohmann::json result = nlohmann::json::array();

            for (const auto& product : *products)
            {
                result.push_back({
                    {"id", product.id},
                    {"category_id", product.category_id},
                    {"name", product.name},
                    {"price", product.price},
                    {"stock", product.stock}
                });
            }


            response.set_header("Content-Type", "application/json");
            response.set_status_code(http::http_status::Ok);
            response.set_body(result);
        }
    );
    server._delete("/api/products/{}", [&_product_service](
        const http::request<nlohmann::json>& request,
        http::response_builder<nlohmann::json>& response,
        boost::smatch& _match
    )
    {
        const std::string id_str = dynamic_get_match(_match, 1);
        int32_t id = 0;

        try
        {
            std::size_t pos = 0;
            const auto parsed_id = std::stoll(id_str, &pos);

            if (pos != id_str.size() && 
                !validation::is_positive_int32(nlohmann::json(parsed_id))
            )
            {
                throw std::runtime_error("Invalid product ID");
            }

            id = static_cast<int32_t>(parsed_id);
        }
        catch (const std::exception &e)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", e.what()}
            });
            return;
        }

        auto existing_product = _product_service.get_by_id(id);

        if (!existing_product)
        {
            handle_db_error(response, existing_product.error());
            return;
        }

        if (!existing_product->has_value())
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body({
                {"error", "Product not found"},
                {"id", id}
            });
            return;
        }

        auto remove_status = _product_service.remove(id);

        if (!remove_status)
        {
            handle_db_error(response, remove_status.error());
            return;
        }

        response.set_status_code(http::http_status::Ok);
        response.set_body({
            {"status", "ok"},
            {"message", "Product was successfully deleted."}
        });
    });
    server.get("/api/products/{}",
        [&_product_service](
            const http::request<nlohmann::json>& request,
            http::response_builder<nlohmann::json>& response,
            boost::smatch &_match
        )
        {
            int32_t product_id = 0;

            try
            {
                const std::string id_str = dynamic_get_match(_match, 1);
                std::size_t parsed = 0;

                try 
                {
                    product_id = std::stoi(id_str, &parsed);
                } catch (const std::exception &e)
                {
                    LOG_ERROR(std::format("Exception raised: {}", e.what()));
                }

                if (parsed != id_str.size() || product_id <= 0)
                    throw std::invalid_argument("Invalid product ID");
            }
            catch (const std::exception &e)
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_header("Content-Type", "application/json");
                response.set_body(nlohmann::json{
                    {"status", "error"},
                    {"message", e.what()}
                });
                return;
            }

            auto product = _product_service.get_by_id(product_id);

            if (!product)
            {
                handle_db_error(response, product.error());
                return;
            }

            response.set_header("Content-Type", "application/json");

            if (product->has_value())
            {
                response.set_status_code(http::http_status::Ok);
                response.set_body(nlohmann::json{
                    {"id", (*product)->id},
                    {"category_id", (*product)->category_id},
                    {"name", (*product)->name},
                    {"price", (*product)->price},
                    {"stock", (*product)->stock}
                });
            }
            else
            {
                response.set_status_code(http::http_status::NotFound);
                response.set_body(nlohmann::json{
                    {"error", "Product not found"},
                    {"id", product_id}
                });
            }
        }
    );
    server.put("/api/products/{}",
        [&_product_service](
            const http::request<nlohmann::json>& request,
            http::response_builder<nlohmann::json>& response,
            boost::smatch& _match
        )
        {
            int32_t product_id = 0;

            try
            {
                const auto id_str = dynamic_get_match(_match, 1);
                size_t pos = 0;

                product_id = std::stoi(id_str, &pos);

                if (pos != id_str.size() || product_id <= 0)
                    throw std::invalid_argument("Invalid product ID");
            }
            catch (const std::exception &e)
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_header("Content-Type", "application/json");
                response.set_body(nlohmann::json{
                    {"status", "error"},
                    {"message", e.what()}
                });
                return;
            }

            try
            {
                const auto& body = request.body;

                auto existing_product = _product_service.get_by_id(product_id);

                if (!existing_product)
                {
                    handle_db_error(response, existing_product.error());
                    return;
                }

                if (!existing_product->has_value())
                {
                    response.set_status_code(http::http_status::NotFound);
                    response.set_body({
                        {"error", "Product not found"},
                        {"id", product_id}
                    });
                    return;
                }

                if (
                    !validation::is_positive_int32(body.value("category_id", nlohmann::json{})) ||
                    !validation::has_string(body, "name") ||
                    !validation::has_string(body, "description") ||
                    !validation::is_positive_int32(body.value("price", nlohmann::json{})) ||
                    !validation::is_positive_int32(body.value("stock", nlohmann::json{}))
                )
                {
                    response.set_status_code(http::http_status::BadRequest);
                    response.set_body({
                        {"status", "error"},
                        {"message", "Invalid product data"}
                    });
                    return;
                }

                products updated_product{
                    product_id,
                    body.at("category_id").get<int32_t>(),
                    body.at("name").get<std::string>(),
                    body.at("description").get<std::string>(),
                    body.at("price").get<int32_t>(),
                    body.at("stock").get<int32_t>()
                };

                auto update_status = _product_service.update(product_id, updated_product);

                if (!update_status)
                {
                    handle_db_error(response, update_status.error());
                    return;
                }

                response.set_status_code(http::http_status::Ok);
                response.set_header("Content-Type", "application/json");
                response.set_body(nlohmann::json{
                    {"status", "ok"},
                    {"message", "Product was successfully updated."}
                });
            }
            catch (const nlohmann::json::exception&)
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_header("Content-Type", "application/json");
                response.set_body(nlohmann::json{
                    {"status", "error"},
                    {"message", "Invalid product data"}
                });
            }
        }
    );
    server.post("/api/products", [&_product_service](
        const http::request<nlohmann::json>& request,
        http::response_builder<nlohmann::json>& response
    )
    {
        const auto& body = request.body;

        response.set_header("Content-Type", "application/json");

        const auto validation = validate_product_schema(body);

        LOG_INFO(std::format("Validation result: {}", validation.ok()));

        if (!validation.ok())
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"error", "Validation failed"},
                {"details", validation.to_json()}
            });
            return;
        }

        try
        {
            products product{
                0,
                body.at("category_id").get<int32_t>(),
                body.at("name").get<std::string>(),
                body.at("description").get<std::string>(),
                body.at("price").get<int32_t>(),
                body.at("stock").get<int32_t>()
            };

            auto product_service = _product_service.create(product);

            if (!product_service)
            {
                handle_db_error(response, product_service.error());
                return;
            }

            response.set_status_code(http::http_status::Created);
            response.set_body({
                {"status", "success"},
                {"message", "Product was successfully added."}
            });
        }
        catch (const std::exception& e)
        {
            LOG_INFO(std::format("Failed to create product: {}", e.what()));

            response.set_status_code(http::http_status::InternalServerError);
            response.set_body({
                {"status", "error"},
                {"message", "Internal server error"}
            });
        }
    });
    // -------------------------------

    // Categories
    server.get("/api/categories", [&_categ_service](
        const http::request<nlohmann::json> &request,
        http::response_builder<nlohmann::json> &response
    )
    {
        auto categories = _categ_service.get_all();

        if (!categories)
        {
            handle_db_error(response, categories.error());
            return;
        }

        if (categories->empty())
        {
            response.set_status_code(http::http_status::Ok);
            response.set_header("Content-Type", "application/json");
            response.set_body(nlohmann::json::array());
            return;
        }

        nlohmann::json resulting_array = nlohmann::json::array();

        for (const auto &category: *categories)
            resulting_array.push_back({
                {"id", category.id},
                {"name", category.name},
                {"description", category.description}
            });

        response.set_status_code(http::http_status::Ok);
        response.set_body(resulting_array);
        response.set_header("Content-Type", "application/json");
    });
    server.post("/api/categories", [&_categ_service](
        const http::request<nlohmann::json> &request,
        http::response_builder<nlohmann::json> &response
    )
    {
        response.set_header("Content-Type", "application/json");

        const auto &body = request.body;

        if (!body.is_object() ||
            !body.contains("name") ||
            !body.contains("description") ||
            !body["name"].is_string() ||
            !body["description"].is_string())
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", "Invalid category data. Name and description are required strings."}
            });
            return;
        }

        const std::string name = body["name"].get<std::string>();
        const std::string description = body["description"].get<std::string>();

        if (name.empty() || description.empty())
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", "Name and description cannot be empty."}
            });
            return;
        }

        categories new_category{0, name, description};

        auto result = _categ_service.create(new_category);

        if (!result)
        {
            handle_db_error(response, result.error());
            return;
        }

        response.set_status_code(http::http_status::Created);
        response.set_body({
            {"status", "success"},
            {"message", "Category was successfully created."}
        });
    }); 
    server.get("/api/categories/{}", [&_categ_service](
        const http::request<nlohmann::json> &request,
        http::response_builder<nlohmann::json> &response,
        boost::smatch &_smatch
    )
    {
        int32_t category_id = 0;

        try 
        {
            const auto categoryid_str = dynamic_get_match(_smatch, 1);
            size_t pos = 0;

            category_id = std::stoi(categoryid_str, &pos);

            if (pos != categoryid_str.size() || category_id <= 0)
                throw std::invalid_argument("Invalid category ID");
        }
        catch (const std::exception &e)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_header("Content-Type", "application/json");
            response.set_body({
                {"status", "error"},
                {"message", "Invalid category ID"}
            });
            return;
        }

        auto selected_category = _categ_service.get_by_id(category_id);

        if (!selected_category)
        {
            handle_db_error(response, selected_category.error());
            return;
        }

        if (!selected_category->has_value())
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_header("Content-Type", "application/json");
            response.set_body({
                {"status", "error"},
                {"message", "Could not find the category with provided ID"}
            });
            return;
        }

        const auto &category = **selected_category;

        response.set_status_code(http::http_status::Ok);
        response.set_header("Content-Type", "application/json");
        response.set_body({
            {"id", category.id},
            {"name", category.name},
            {"description", category.description}
        });
    });
    server._delete("/api/categories/{}", [&_categ_service](
       const http::request<nlohmann::json> &request,
       http::response_builder<nlohmann::json> &response,
       boost::smatch &_match
    ){
        response.set_header("Content-Type", "application/json");

        int32_t id = 0;

        try 
        {
            const std::string id_str = dynamic_get_match(_match, 1);
            size_t pos = 0;

            id = std::stoi(id_str, &pos);

            if (pos != id_str.size() || id <= 0)
                throw std::invalid_argument("Invalid category ID");
        }
        catch (const std::exception &e)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", "Invalid category ID"}
            });
            return;
        }

        auto existing_category = _categ_service.get_by_id(id);

        if (!existing_category)
        {
            handle_db_error(response, existing_category.error());
            return;
        }

        if (!existing_category->has_value())
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body({
                {"status", "error"},
                {"message", "Category not found"}
            });
            return;
        }

        auto remove_status = _categ_service.remove(id);

        if (!remove_status)
        {
            handle_db_error(response, remove_status.error());
            return;
        }

        response.set_status_code(http::http_status::Ok);
        response.set_body({
            {"status", "ok"},
            {"message", "Category was successfully removed."}
        });
    });
    server.put("/api/categories/{}", [&_categ_service](
       const http::request<nlohmann::json> &request,
       http::response_builder<nlohmann::json> &response,
       boost::smatch &_match
    ){
        response.set_header("Content-Type", "application/json");

        try 
        {
            const auto id_str = dynamic_get_match(_match, 1);
            size_t pos = 0;

            const int32_t id = std::stoi(id_str, &pos);


            if (pos != id_str.size() || id <= 0)
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_body({
                    {"status", "error"},
                    {"message", "Invalid category ID"}
                });
                return;
            }

            const auto &json_content = request.body;

            if (!json_content.is_object() ||
                !json_content.contains("name") ||
                !json_content.contains("description") ||
                !json_content["name"].is_string() ||
                !json_content["description"].is_string()
            )
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_body({
                    {"status", "error"},
                    {"message", "Invalid category data"}
                });
                return;
            }

            const std::string name = json_content["name"].get<std::string>();
            const std::string description = json_content["description"].get<std::string>();

            if (name.empty() || description.empty())
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_body({
                    {"status", "error"},
                    {"message", "Name and description cannot be empty"}
                });
                return;
            }

            auto existing_category = _categ_service.get_by_id(id);

            if (!existing_category)
            {
                handle_db_error(response, existing_category.error());
                return;
            }

            if (!existing_category->has_value())
            {
                response.set_status_code(http::http_status::NotFound);
                response.set_body({
                    {"status", "error"},
                    {"message", "Category not found"}
                });
                return;
            }

            categories category{id, name, description};

            auto update_status = _categ_service.update(id, category);

            if (!update_status)
            {
                handle_db_error(response, update_status.error());
                return;
            }

            response.set_status_code(http::http_status::Ok);
            response.set_body({
                {"status", "ok"},
                {"message", "Category was successfully updated"}
            });
        }
        catch (const std::exception &e)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", e.what()}
            });
        }
    });
    server.get("/api/cart", [&_cart_service, &_cart_items_service](const http::request<nlohmann::json> &request, http::response_builder<nlohmann::json> &response){
        if (!request.authContext)
        {
            response.set_status_code(http::http_status::Unauthorized);
            return;
        }

        const int32_t user_id = request.authContext->user_id;

        LOG_INFO(std::format("Authenticated user: {}", user_id));

        auto cart = _cart_service.get_by_user_id(user_id);

        if (!cart)
        {
            handle_db_error(response, cart.error());
            return;
        }

        if (!cart->has_value())
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body({
                {"status", "error"},
                {"message", "Cart is not found."}
            });
            return;
        }

        auto items = _cart_items_service.get_by_cart_id((*cart)->id);

        if (!items)
        {
            handle_db_error(response, items.error());
            return;
        }

        response.set_status_code(http::http_status::Ok);

        auto ret_json = json::object();
        ret_json["id"] = (*cart)->id;
        ret_json["items"] = json::array();

        if (!items->empty())
        {
            for (const auto &item: *items)
            {
                auto obj = nlohmann::json{
                    {"id", item.id},
                    {"cart_id", item.cart_id},
                    {"product_id", item.product_id},
                    {"quantity", item.quantity}
                };

                ret_json["items"].push_back(obj);
            }
        }

        response.set_body(ret_json);
    });
    server.put("/api/cart/items/{}", 
        [&_cart_service, &_cart_items_service](
            const http::request<nlohmann::json> &request, http::response_builder<nlohmann::json> &response,
            boost::smatch &_match
        ){
        if (!request.authContext)
        {
            response.set_status_code(http::http_status::Unauthorized);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Authentication required"}
            });
            return;
        }

        const int32_t user_id = request.authContext->user_id;

        auto cart = _cart_service.get_by_user_id(user_id);

        if (!cart)
        {
            handle_db_error(response, cart.error());
            return;
        }

        if (!cart->has_value())
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"error", "The user cart could not be found"}
            });
            return;
        }

        int32_t item_id = 0;

        try 
        {
            const std::string id_str = dynamic_get_match(_match, 1);
            std::size_t pos = 0;

            item_id = std::stoi(id_str, &pos);

            if (pos != id_str.size() || item_id <= 0)
                throw std::invalid_argument("Invalid cart item ID");
        }
        catch (const std::exception &e)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Invalid cart item ID"}
            });
            return;
        }

        auto cart_item = _cart_items_service.get_by_id(item_id);

        if (!cart_item)
        {
            handle_db_error(response, cart_item.error());
            return;
        }

        if (!cart_item->has_value())
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body({
                {"status", "error"},
                {"message", "Cart item not found"}
            });
            return;
        }

        if ((*cart_item)->cart_id != (*cart)->id)
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Provided Cart item ID and cart ID are not matching"}
            });
            return;
        }

        if (
            !request.body.is_object() ||
            !request.body.contains("quantity") || 
            !request.body["quantity"].is_number_integer()
        )
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "The provided is not provided or is not an integer"}
            });
            return;
        }

        const int32_t quantity = request.body["quantity"].get<int32_t>();

        if (quantity <= 0)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Quantity cannot be less than zero"}
            });
            return;
        }

        db_status update_status = _cart_items_service.update_quantity((*cart_item)->id, quantity);

        if (!update_status)
        {
            handle_db_error(response, update_status.error());
            return;
        }

        response.set_status_code(http::http_status::Ok);
        response.set_body(nlohmann::json{
            {"status", "ok"},
            {"message", "Update completed successfully"}
        });
    });
    server.post("/api/cart/items", [&_product_service, &_cart_service, &_cart_items_service](
        const http::request<nlohmann::json> &request, 
        http::response_builder<nlohmann::json> &response)
    {
        if (!request.authContext)
        {
            response.set_status_code(http::http_status::Unauthorized);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Authentication required"}
            });
            return;
        }

        const int32_t user_id = request.authContext->user_id;

        if (!request.body.contains("product_id") ||
            !request.body.contains("quantity") || 
            !validation::is_positive_int32(request.body["product_id"]) ||
            !validation::is_positive_int32(request.body["quantity"])    
        )
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Quantity must be an integer"}
            });
            return;
        }

        const int32_t product_id = request.body["product_id"];
        const int32_t quantity = request.body["quantity"];

        auto product = _product_service.get_by_id(product_id);

        if (!product)
        {
            handle_db_error(response, product.error());
            return;
        }

        if (!product->has_value())
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "The product is not found"}
            });
            return;
        }

        auto cart = _cart_service.get_by_user_id(user_id);

        if (!cart)
        {
            handle_db_error(response, cart.error());
            return;
        }

        if (!cart->has_value())
        {
            carts new_cart{
                .id = 0,
                .user_id = user_id
            };

            auto creation_status = _cart_service.create(new_cart);

            if (!creation_status)
            {
                handle_db_error(response, creation_status.error());
                return;
            }

            cart = _cart_service.get_by_user_id(user_id);

            if (!cart)
            {
                handle_db_error(response, cart.error());
                return;
            }

            if (!cart->has_value())
            {
                response.set_status_code(http::http_status::InternalServerError);
                response.set_body({
                    {"status", "error"},
                    {"message", "Cart was not found after creation"}
                });
                return;
            }
        }

        auto existing_item = _cart_items_service.get_by_cart_and_product((*cart)->id, product_id);

        if (!existing_item)
        {
            handle_db_error(response, existing_item.error());
            return;
        }

        if (existing_item->has_value())
        {
            if ((*existing_item)->quantity > std::numeric_limits<int32_t>::max() - quantity)
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_body({
                    {"status", "error"},
                    {"message", "Requested quantity too large"}
                });
                return;
            }

            auto update_status = _cart_items_service.update_quantity(
                (*existing_item)->id, 
                (*existing_item)->quantity + quantity
            );

            if (!update_status)
            {
                handle_db_error(response, update_status.error());
                return;
            }
        }
        else 
        {
            cart_items item{
                .id = 0,
                .cart_id = (*cart)->id,
                .product_id = product_id,
                .quantity = quantity
            };

            auto creation_status = _cart_items_service.create(item);

            if (!creation_status)
            {
                handle_db_error(response, creation_status.error());
                return;
            }
        }

        response.set_status_code(http::http_status::Created);
        response.set_body({
            {"status", "ok"},
            {"message", "Product added to the cart."}
        });
    }); 
    server._delete("/api/cart/items/{}",
        [&_cart_service, &_cart_items_service](
            const http::request<nlohmann::json>& request,
            http::response_builder<nlohmann::json>& response,
            boost::smatch& _match
        )
        {
            if (!request.authContext)
            {
                response.set_status_code(http::http_status::Unauthorized);
                response.set_body({
                    {"status", "error"},
                    {"message", "Authentication required"}
                });
                return;
            }

            int32_t id = 0;

            try
            {
                const std::string id_str = dynamic_get_match(_match, 1);
                std::size_t pos = 0;

                id = std::stoi(id_str, &pos);

                if (pos != id_str.size() || id <= 0)
                    throw std::invalid_argument("Invalid cart item ID");
            }
            catch (const std::exception&)
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_body({
                    {"status", "error"},
                    {"message", "Invalid cart item ID"}
                });
                return;
            }

            const int32_t user_id = request.authContext->user_id;

            auto cart = _cart_service.get_by_user_id(user_id);

            if (!cart)
            {
                handle_db_error(response, cart.error());
                return;
            }

            if (!cart->has_value())
            {
                response.set_status_code(http::http_status::NotFound);
                response.set_body({
                    {"status", "error"},
                    {"message", "Cart not found"}
                });
                return;
            }

            auto cart_item = _cart_items_service.get_by_id(id);

            if (!cart_item)
            {
                handle_db_error(response, cart_item.error());
                return;
            }

            if (!cart_item->has_value() || (*cart_item)->cart_id != (*cart)->id)
            {
                response.set_status_code(http::http_status::NotFound);
                response.set_body({
                    {"status", "error"},
                    {"message", "Cart item not found"}
                });
                return;
            }

            auto remove_status = _cart_items_service.remove(id);

            if (!remove_status)
            {
                handle_db_error(response, remove_status.error());
                return;
            }

            response.set_status_code(http::http_status::Ok);
            response.set_body({
                {"status", "error"},
                {"message", "Cart item successfully removed"}
            });
        }
    );
    server._delete("/api/cart", 
        [&_cart_service, &_cart_items_service](
            const http::request<nlohmann::json> &request,
            http::response_builder<nlohmann::json> &response,
            boost::smatch &_smatch
        )
        {
            if (!request.authContext)
            {
                response.set_status_code(http::http_status::Unauthorized);  
                response.set_body({
                    {"status", "error"},
                    {"message", "Authentication required"}
                });
                return;
            }

            int32_t user_id = request.authContext->user_id;

            auto cart = _cart_service.get_by_user_id(user_id);

            if (!cart)
            {
                handle_db_error(response, cart.error());
                return;
            }

            if (!cart->has_value())
            {
                response.set_status_code(http::http_status::NotFound);
                response.set_body({
                    {"status", "error"},
                    {"message", "The cart is not found"}
                });
                return;
            }

            auto remove_status = _cart_items_service.remove_by_cart_id((*cart)->id);
            if (!remove_status)
            {
                handle_db_error(response, remove_status.error());
                return;
            }

            response.set_status_code(http::http_status::Ok);
            response.set_body(nlohmann::json{
                {"status", "ok"},
                {"message", "Cart cleared successfully"}
            });
        }
    );
    server.start();
}
