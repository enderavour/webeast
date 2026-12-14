#include "include/cart_items.hpp"

cart_items_service::cart_items_service(orm::database &db): c_items_repo(db) {}

db_status cart_items_service::create(const cart_items &item)
{
    return c_items_repo.create(item);
}

db_result<std::optional<cart_items>> cart_items_service::get_by_id(int32_t id)
{
    return c_items_repo.get_by_id(id);
}


db_result<std::vector<cart_items>> cart_items_service::get_by_cart_id(int32_t cart_id)
{
    return c_items_repo.get_by_cart_id(cart_id);
}


db_result<std::optional<cart_items>> cart_items_service::get_by_cart_and_product(int32_t cart_id, int32_t product_id)
{
    return c_items_repo.get_by_cart_and_product(cart_id, product_id);
}

db_status cart_items_service::update_quantity(int32_t id, int32_t quantity)
{
    return c_items_repo.update_quantity(id, quantity);
}

db_status cart_items_service::remove(int32_t id)
{
    return c_items_repo.remove(id);
}

db_status cart_items_service::remove_by_cart_id(int32_t cart_id)
{
    return c_items_repo.remove_by_cart_id(cart_id);
}
