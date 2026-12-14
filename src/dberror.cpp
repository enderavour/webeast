#include "include/dberror.hpp"
#include "include/logger.hpp"
#include "include/http.hpp"
#include <format>

void handle_db_error(http::response_builder<nlohmann::json> &response, const db_error &error)
{
    LOG_ERROR(std::format(
        "Database error: {} | SQL error: {}",
        error.message,
        error.sql 
    ));

    response.set_status_code(http::http_status::InternalServerError);

    response.set_body(nlohmann::json{
        {"status", "error"},
        {"message", "Internal server error"}
    });
}