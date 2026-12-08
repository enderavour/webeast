#ifndef CARTS_ITEMS_REPOSITORY_IMPL
#define CARTS_ITEMS_REPOSITORY_IMPL

#include "../../models/cart_items.hpp"
#include "../../include/orm/error.hpp"
#include <optional>
#include <vector>

class carts_items_repository
{
public:
    carts_items_repository(orm::database &db);
    db_status create(const cart_items &item);
    db_result<std::optional<cart_items>> get_by_id(int32_t id);
    db_result<std::vector<cart_items>> get_by_cart_id(int32_t cart_id);
    db_result<std::optional<cart_items>> get_by_cart_and_product(int32_t cart_id, int32_t product_id);
    db_status update_quantity(int32_t id, int32_t quantity);
    db_status remove(int32_t id);
    db_status remove_by_cart_id(int32_t cart_id);
public:
    orm::database &m_db;
};


#endif
