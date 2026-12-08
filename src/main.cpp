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

#include <dotenv.h>
#include <sodium.h>
#include <format>

#include <chrono>
#include <string>

static conf::config_opts CONFIG_OPTS = defaults::CONFIG.get_config_opts();

int32_t main()
{
    sv::server server("127.0.0.1", 8080);

    orm::database db(defaults::DB_PATH);
    models::create_all_tables(db);

    product_service prod_service(db);
    category_service categ_service(db);
    carts_service cservice(db);
    cart_items_service citems_service(db);
    user_service uservice(db);

    dotenv denv("../.env");
    const std::string jwt_secret = denv.get("JWT_SECRET", "");

    if (sodium_init() < 0)
    {
        LOG_ERROR("Could not initialize libsodium");
        std::exit(-1);
    }

    jwt_service jwt(jwt_secret);
    auth_middleware auth(jwt);

    for (const categories &category: generate_mock_categories())
        categ_service.create(category);

    rt::router router;
    server.include_router(router);

    // Timing Middleware
    server.use([](auto &req, auto &res, auto next)
    {
        LOG_INFO("Timing middleware: BEFORE next");
        auto t1 = std::chrono::high_resolution_clock::now();
        next();
        auto t2 = std::chrono::high_resolution_clock::now();
        LOG_INFO("Timing middleware: AFTER next");

        auto ms = std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();

        LOG_INFO( std::format("Time elapsed for request: {} us", ms));
    });

    // JWT middleware
    server.use(auth_middleware{auth});

    // Login
    server.post("/api/auth/login", [&uservice, &jwt](
        const http::request<nlohmann::json>& request,
        http::response_builder<nlohmann::json>& response
    ){
        const auto &body = request.m_Body;

        if (!body.contains("email") || !body.contains("password"))
        {
            response.set_status_code(http::http_status::BadRequest);
            return;
        }

        auto user = uservice.get_by_email(
            body["email"].get<std::string>()
        );

        if (!user || !security::verify_password(
            body["password"].get<std::string>(),
            user->password_hash
        ))
        {
            response.set_status_code(http::http_status::Unauthorized);
            response.set_body({
                {"error", "Invalid email or password"}
            });
            return;
        }

        const std::string token = jwt.create_token(user->id);

        response.set_status_code(http::http_status::Ok);
        response.set_header("Content-Type", "application/json");

        response.set_body({
            {"access_token", token},
            {"token_type", "Bearer"}
        });
    });

    // Register
    server.post("/api/auth/register", [&uservice](
        const http::request<nlohmann::json>& request,
        http::response_builder<nlohmann::json>& response
    ) {
        const auto& body = request.m_Body;

        if (!body.contains("email") ||
            !body.contains("password") ||
            !body.contains("first_name") ||
            !body.contains("last_name") ||
            !body["email"].is_string() ||
            !body["password"].is_string() ||
            !body["first_name"].is_string() ||
            !body["last_name"].is_string())
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"error", "Invalid registration data"}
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
                {"error", "Fields cannot be empty"}
            });
            return;
        }

        if (uservice.get_by_email(email))
        {
            response.set_status_code(http::http_status::Conflict);
            response.set_body({
                {"error", "User with this email already exists"}
            });
            return;
        }

        users user{};
        user.email = email;
        user.password_hash = security::hash_password(password);
        user.first_name = first_name;
        user.last_name = last_name;
        user.role = static_cast<int32_t>(users_roles::User);

        uservice.create(user);

        response.set_status_code(http::http_status::Created);
        response.set_header("Content-Type", "application/json");
        response.set_body({
            {"message", "User successfully registered"}
        });
    });

    // Products
    server.get("/api/products",
        [&prod_service](
            const http::request<nlohmann::json>& request,
            http::response_builder<nlohmann::json>& response
        )
        {
            auto products = prod_service.get_all();

            nlohmann::json result = nlohmann::json::array();

            for (const auto& product : products)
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
    server._delete("/api/products/{}", [&prod_service](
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

            if (pos != id_str.size() ||
                parsed_id <= 0 ||
                parsed_id > std::numeric_limits<int32_t>::max())
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_body({
                    {"status", "error"},
                    {"message", "Invalid product ID"}
                });
                return;
            }

            id = static_cast<int32_t>(parsed_id);
        }
        catch (const std::exception&)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body({
                {"status", "error"},
                {"message", "Invalid product ID"}
            });
            return;
        }

        if (!prod_service.remove(id))
        {
            response.set_status_code(http::http_status::InternalServerError);
            response.set_body({
                {"status", "error"},
                {"message", "Could not remove the product"}
            });
            return;
        }

        response.set_status_code(http::http_status::Ok);
        response.set_body({
            {"status", "ok"},
            {"message", "Product was successfully deleted."}
        });
    });
    server.get("/api/products/{}",
        [&prod_service](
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

                product_id = std::stoi(id_str, &parsed);

                if (parsed != id_str.size() || product_id <= 0)
                    throw std::invalid_argument("Invalid product ID");
            }
            catch (const std::exception &e)
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_header("Content-Type", "application/json");
                response.set_body(nlohmann::json{
                    {"error", e.what()}
                });
                return;
            }

            std::optional<products> product = prod_service.get_by_id(product_id);

            response.set_header("Content-Type", "application/json");

            if (product.has_value())
            {
                response.set_status_code(http::http_status::Ok);
                response.set_body(nlohmann::json{
                    {"id", product->id},
                    {"category_id", product->category_id},
                    {"name", product->name},
                    {"price", product->price},
                    {"stock", product->stock}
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
        [&prod_service](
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
                const auto& body = request.m_Body;

                products updated_product{
                    product_id,
                    body.at("category_id").get<int32_t>(),
                    body.at("name").get<std::string>(),
                    body.at("description").get<std::string>(),
                    body.at("price").get<int32_t>(),
                    body.at("stock").get<int32_t>()
                };

                prod_service.update(product_id, updated_product);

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
    server.post("/api/products", [&prod_service](
        const http::request<nlohmann::json>& request,
        http::response_builder<nlohmann::json>& response
    )
    {
        const auto& body = request.m_Body;

        response.set_header("Content-Type", "application/json");

        const auto validation = validate_product_schema(body);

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

            prod_service.create(product);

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
                {"error", "Internal server error"}
            });
        }
    });
    // -------------------------------

    // Categories
    server.get("/api/categories", [&categ_service](
        const http::request<nlohmann::json> &request,
        http::response_builder<nlohmann::json> &response
    )
    {
        auto categories = categ_service.get_all();

        LOG_INFO(std::format("All categories: {}", categories.size()));

        if (categories.empty())
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body(nlohmann::json{
                {"error", "Categories are empty"}
            });
            response.set_header("Content-Type", "nlohmann/json");
            return;
        }

        nlohmann::json resulting_array = nlohmann::json::array();

        for (const auto &category: categories)
            resulting_array.push_back({
                {"id", category.id},
                {"name", category.name},
                {"description", category.description}
            });

        response.set_status_code(http::http_status::Ok);
        response.set_body(resulting_array);
        response.set_header("Content-Type", "application/json");
    });
    server.get("/api/categories/{}", [&categ_service](
        const http::request<nlohmann::json> &request,
        http::response_builder<nlohmann::json> &response,
        boost::smatch &_smatch
    )
    {
        auto categoryid_str = dynamic_get_match(_smatch, 1);
        int32_t category_id;
        category_id = std::stoi(categoryid_str, nullptr);

        auto selected_category = categ_service.get_by_id(category_id);

        if (!selected_category)
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_header("Content-Type", "application/json");
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Could not find the category with provided ID."}
            });
            return;
        }

        response.set_status_code(http::http_status::Ok);
        response.set_header("Content-Type", "application/json");
        response.set_body(nlohmann::json{
            {"id", selected_category->id},
            {"name", selected_category->name},
            {"description", selected_category->description}
        });
    });
    server.post("/api/categories",
        [&categ_service](
            const http::request<nlohmann::json> &request,
            http::response_builder<nlohmann::json> &response
        )
        {
            try
            {
                auto body = request.m_Body;

                categories category{};

                category.description = body.at("name").get<std::string>();
                category.name = body.at("description").get<std::string>();

                categ_service.create(category);

                response.set_status_code(http::http_status::Ok);
                response.set_header("Content-Type", "application/json");
                response.set_body(nlohmann::json{
                    {"status", "ok"},
                    {"message", "Category created successfully"}
                });
            } catch (const nlohmann::json::exception &e)
            {
                response.set_status_code(http::http_status::BadRequest);
                response.set_header("Content-Type", "application/json");
                response.set_body(nlohmann::json{
                    {"status", "error"},
                    {"message", "Invalid category data"}
                });
            }
        }
    );

    server._delete("/api/categories/{}", [&categ_service](
       const http::request<nlohmann::json> &request,
       http::response_builder<nlohmann::json> &response,
       boost::smatch &_match
    ){

        const std::string id_str = dynamic_get_match(_match, 1);
        int32_t id;

        try
        {
            size_t pos = 0;
            id = std::stoi(id_str, &pos);
            if (pos != id_str.size() || id <= 0)
                throw std::invalid_argument("Invalid category id");

        } catch (const std::exception &e)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_header("Content-Type", "application/json");
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Invalid category ID"}
            });
            return;
        }

        if (!categ_service.remove(id))
        {
            response.set_status_code(http::http_status::InternalServerError);
            response.set_header("Content-Type", "application/json");
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", "Could not remove the category"}
            });
            return;
        }

        response.set_status_code(http::http_status::Ok);
        response.set_header("Content-Type", "application/json");
        response.set_body(nlohmann::json{
            {"status", "ok"},
            {"message", "Category was successfully removed."}
        });
        return;
    });
    server.put("/api/categories/{}", [&categ_service](
       const http::request<nlohmann::json> &request,
       http::response_builder<nlohmann::json> &response,
       boost::smatch &_match
    ){
        try
        {
            auto json_content = request.m_Body;

            int32_t id = std::stoi(dynamic_get_match(_match, 1));

            categories category{};

            category.name = json_content["name"].get<std::string>();
            category.description = json_content["description"].get<std::string>();

            categ_service.update(id, category);

            response.set_status_code(http::http_status::Ok);
            response.set_header("Content-Type", "application/json");
            response.set_body(nlohmann::json{
                {"status", "ok"},
                {"message", "Category was successfully updated."}
            });
        } catch (const std::exception &e)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"status", "error"},
                {"message", e.what()}
            });
        }
    });
    server.get("/api/cart", [&cservice, &citems_service](const http::request<nlohmann::json> &request, http::response_builder<nlohmann::json> &response){
        if (!request.m_authContext)
        {
            response.set_status_code(http::http_status::Unauthorized);
            return;
        }

        const int32_t user_id = request.m_authContext->user_id;

        LOG_INFO(std::format("Authenticated user: {}", user_id));

        auto cart = cservice.get_by_user_id(user_id);

        if (!cart)
        {
            LOG_INFO("Cart not found on user");

            response.set_status_code(http::http_status::NotFound);
            response.set_body({
                {"error", "Cart not found"}
            });
            return;
        }

        auto items = citems_service.get_by_cart_id(cart->id);

        response.set_status_code(http::http_status::Ok);

        auto ret_json = json::object();
        ret_json["id"] = cart->id;
        ret_json["items"] = json::array();

        if (!items.empty())
        {
            for (const auto &item: items)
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
        [&cservice, &citems_service](
            const http::request<nlohmann::json> &request, http::response_builder<nlohmann::json> &response,
            boost::smatch &_match
        ){
        if (!request.m_authContext)
        {
            response.set_status_code(http::http_status::Unauthorized);
            response.set_body(nlohmann::json{
                {"error", "Authentication required"}
            });
            return;
        }

        const int32_t user_id = request.m_authContext->user_id;

        auto cart = cservice.get_by_user_id(user_id);

        if (!cart)
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body(nlohmann::json{
                {"status", "Not found"},
                {"error", "The user cart could not be found"}
            });
            return;
        }

        const int32_t item_id = std::stol(dynamic_get_match(_match, 1));

        auto cart_item = citems_service.get_by_id(item_id);

        if (!cart_item)
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body(nlohmann::json{
                {"status", "Not found"},
                {"error", "The cart item could not be found by the provided ID."}
            });
            return;
        }

        if (cart_item->cart_id != cart->id)
        {
            response.set_status_code(http::http_status::Forbidden);
            response.set_body(nlohmann::json{
                {"status", "Not found"},
                {"error", "Provided Cart item ID and cart ID are not matching"}
            });
            return;
        }

        if (!request.m_Body.contains("quantity") || !request.m_Body["quantity"].is_number_integer())
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"error", "The provided is not provided or is not an integer"}
            });
            return;
        }

        const int32_t quantity = request.m_Body["quantity"];

        if (quantity <= 0)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"error", "Quantity cannot be less than zero"}
            });
            return;
        }

        citems_service.update_quantity(cart_item->id, quantity);

        response.set_status_code(http::http_status::Ok);
        response.set_body(nlohmann::json{
            {"status", "ok"},
            {"message", "Update completed successfully"}
        });
    });
    server.post("/api/cart/items", [&prod_service, &cservice, &citems_service](
        const http::request<nlohmann::json> &request, 
        http::response_builder<nlohmann::json> &response)
    {
        if (!request.m_authContext)
        {
            response.set_status_code(http::http_status::Unauthorized);
            response.set_body(nlohmann::json{
                {"error", "Authentication required"}
            });
            return;
        }

        const int32_t user_id = request.m_authContext->user_id;

        if (!request.m_Body.contains("product_id") ||
            !request.m_Body.contains("quantity") || 
            !request.m_Body["product_id"].is_number_integer() ||
            !request.m_Body["quantity"].is_number_integer())
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"error", "Quantity must be an integer"}
            });
            return;
        }

        const int32_t product_id = request.m_Body["product_id"];
        const int32_t quantity = request.m_Body["quantity"];

        if (product_id <= 0 || quantity <= 0)
        {
            response.set_status_code(http::http_status::BadRequest);
            response.set_body(nlohmann::json{
                {"error", "Product ID and quantity must be greater than zero"}
            });
            return;
        }

        auto product = prod_service.get_by_id(product_id);

        if (!product)
        {
            response.set_status_code(http::http_status::NotFound);
            response.set_body(nlohmann::json{
                {"error", "The product is not found"}
            });
            return;
        }

        auto cart = cservice.get_by_user_id(user_id);

        if (!cart)
        {
            carts new_cart{
                .id = 0,
                .user_id = user_id
            };

            cservice.create(new_cart);
            cart = cservice.get_by_user_id(user_id);

            if (!cart)
            {
                response.set_status_code(http::http_status::InternalServerError);
                response.set_body(nlohmann::json{
                    {"error", "Error creating the cart"}
                });
                return;
            }
        }

        auto existing_item = citems_service.get_by_cart_and_product(cart->id, product_id);

        if (existing_item)
        {
            citems_service.update_quantity(
                existing_item->id, 
                existing_item->quantity + quantity
            );
        }
        else 
        {
            cart_items item{
                .id = 0,
                .cart_id = cart->id,
                .product_id = product_id,
                .quantity = quantity
            };

            citems_service.create(item);
        }

        response.set_status_code(http::http_status::Created);
        response.set_body({
            {"message", "Product added to the cart."}
        });
    }); 
    server._delete("/api/cart/items/{}",
        [&cservice, &citems_service](
            const http::request<nlohmann::json>& request,
            http::response_builder<nlohmann::json>& response,
            boost::smatch& _match
        )
        {
            if (!request.m_authContext)
            {
                response.set_status_code(http::http_status::Unauthorized);
                response.set_body({
                    {"error", "Authentication required"}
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
                    {"error", "Invalid cart item ID"}
                });
                return;
            }

            const int32_t user_id = request.m_authContext->user_id;

            auto cart = cservice.get_by_user_id(user_id);

            if (!cart)
            {
                response.set_status_code(http::http_status::NotFound);
                response.set_body({
                    {"error", "Cart not found"}
                });
                return;
            }

            auto cart_item = citems_service.get_by_id(id);

            if (!cart_item || cart_item->cart_id != cart->id)
            {
                response.set_status_code(http::http_status::NotFound);
                response.set_body({
                    {"error", "Cart item not found"}
                });
                return;
            }

            if (!citems_service.remove(id))
            {
                response.set_status_code(http::http_status::InternalServerError);
                response.set_body({
                    {"error", "Could not remove cart item"}
                });
                return;
            }

            response.set_status_code(http::http_status::Ok);
            response.set_body({
                {"message", "Cart item successfully removed"}
            });
        }
    );
    server._delete("/api/cart", 
        [&cservice, &citems_service](
            const http::request<nlohmann::json> &request,
            http::response_builder<nlohmann::json> &response,
            boost::smatch &_smatch
        )
        {
            if (!request.m_authContext)
            {
                response.set_status_code(http::http_status::Unauthorized);  
                response.set_body({"error", "Authentication required"});
                return;
            }

            int32_t user_id = request.m_authContext->user_id;

            auto cart = cservice.get_by_user_id(user_id);

            if (!cart)
            {
                response.set_status_code(http::http_status::NotFound);
                response.set_body({
                    {"status", "error"},
                    {"message", "The cart is not found"}
                });
                return;
            }

            citems_service.remove_by_cart_id(cart->id);

            response.set_status_code(http::http_status::Ok);
            response.set_body(nlohmann::json{
                {"status", "ok"},
                {"message", "Cart cleared successfully"}
            });
        }
    );
    server.start();
}
