#ifndef DBERROR_IMPL_HPP
#define DBERROR_IMPL_HPP

#include "http.hpp"
#include "orm/error.hpp"
#include <nlohmann/json.hpp>

void handle_db_error(http::response_builder<nlohmann::json> &response, const db_error &error);

#endif