#ifndef AUTH_MIDDLEWARE_IMPL_H
#define AUTH_MIDDLEWARE_IMPL_H

#include "auth_context.hpp"
#include "jwt_service.hpp"
#include "http.hpp"
#include <utility>
#include <nlohmann/json.hpp>
#include <unordered_set>

// The list of paths which do not require authentication middleware
static const std::unordered_set<std::string> PUBLIC_ROUTES = {
    "/api/auth/register",
    "/api/auth/login",
    "/api/categories",
    "/api/products"
};

bool matches_dynamic_route(const std::string &path, const std::string &prefix);
bool is_public_route(http::http_method method, const std::string &path);

class auth_middleware
{
public:
    explicit auth_middleware(jwt_service &jwt): _jwt(jwt) {}

    template<typename Request, typename Response, typename Next>
    void operator()(Request &req, Response &resp, Next next)
    {
        const auto &path = req.path;

        if (is_public_route(req.method, req.path))
        {
            next();
            return;
        }

        auto authorization = req.headers["Authorization"];

        if (authorization.empty() || !authorization.starts_with("Bearer "))
        {
            LOG_ERROR("Authorization token is missing");
            resp.set_status_code(http::http_status::Unauthorized);
            resp.set_body(nlohmann::json{
                {"error", {
                    {"code", "INVALID_TOKEN"},
                    {"message", "Auhtorization token is missing"}
                }}
            }.dump());
            return;
        }

        const auto token = authorization.substr(7);

        auto user_id = _jwt.verify_token(token);

        if (!user_id)
        {
            LOG_ERROR("Auhtorization token is invalid or expired");
            resp.set_status_code(http::http_status::Unauthorized);
            resp.set_header("Content-Type", "application/json");
            resp.set_body(nlohmann::json{
                {"error", {
                    {"code", "INVALID_TOKEN"},
                    {"message", "Auhtorization token is invalid or expired"}
                }}
            }.dump());
            return;
        }

        req.authContext = auth_context{.user_id = static_cast<int32_t>(user_id.value())};

        next();
    }
private:
    jwt_service &_jwt;
};

bool matches_dynamic_route(const std::string &path, const std::string &prefix)
{
    if (!path.starts_with(prefix))
        return false;

    const auto id = path.substr(prefix.size());

    return !id.empty() && id.find("/") == std::string::npos;
}

bool is_public_route(http::http_method method, const std::string& path)
{
    if (PUBLIC_ROUTES.contains(path))
    {
        return true;
    }

    if (method == http::http_method::Get &&
        (matches_dynamic_route(path, "/api/categories/") ||
         matches_dynamic_route(path, "/api/products/")))
    {
        return true;
    }

    if ((method == http::http_method::Put || method == http::http_method::Delete) &&
        matches_dynamic_route(path, "/api/products/"))
    {
        return true;
    }

    return false;
}

#endif
