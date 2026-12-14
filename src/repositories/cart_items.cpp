#include "include/cart_items.hpp"
#include "include/carts.hpp"
#include "include/product.hpp"
#include <tuple>

carts_items_repository::carts_items_repository(orm::database &db): m_db(db) {}

db_status carts_items_repository::create(const cart_items &item)
{
    return m_db.insert<cart_items>(item);
}

db_result<std::optional<cart_items>> carts_items_repository::get_by_id(int32_t id)
{
    auto condition = orm::where(&cart_items::id, id);

    auto result = m_db.select<cart_items>(condition);

    if (!result)
        return std::unexpected(result.error());

    if (result->empty())
        return std::nullopt;

    return result->front();
}

db_result<std::vector<cart_items>> carts_items_repository::get_by_cart_id(int32_t id)
{
    auto condition = orm::where(&cart_items::cart_id, id);
    return m_db.select<cart_items>(condition);
}

db_result<std::optional<cart_items>> carts_items_repository::get_by_cart_and_product(int32_t cart_id, int32_t product_id)
{
    auto condition_cart = orm::where(&cart_items::cart_id, cart_id);
    auto condition_product = orm::where(&cart_items::product_id, product_id);

    auto result = m_db.select<cart_items>(condition_cart, condition_product);

    if (!result)
        return std::unexpected(result.error());

    if (result->empty())
        return std::nullopt;

    return result->front();
}

db_status carts_items_repository::update_quantity(int32_t id, int32_t quantity)
{
    auto fields = std::make_tuple(orm::set(&cart_items::quantity, quantity));

    auto update_id = orm::where(&cart_items::id, id);

    return m_db.update<cart_items>(fields, update_id);
}

db_status carts_items_repository::remove(int32_t id)
{
    auto condition = orm::where(&cart_items::id, id);

    return m_db.remove<cart_items>(condition);
}

db_status carts_items_repository::remove_by_cart_id(int32_t cart_id)
{
    auto condition = orm::where(&cart_items::cart_id, cart_id);

    return m_db.remove<cart_items>(condition);
}
