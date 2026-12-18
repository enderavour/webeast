#include "include/product.hpp"
#include "../models/products.hpp"
#include <optional>

product_repository::product_repository(orm::database &db): m_db(db) {}

db_result<std::vector<products>> product_repository::select_all()
{
    return m_db.select_all<products>();
}

db_result<std::optional<products>> product_repository::select_by_id(int32_t id)
{
    auto condition = orm::where(&products::id, id);
    auto matching_products = m_db.select<products>(condition);

    if (!matching_products)
        return std::unexpected(matching_products.error());

    if (matching_products->empty())
        return std::nullopt;

    return matching_products->front();
}

db_status product_repository::remove(int32_t id)
{
    auto condition = orm::where(&products::id, id);

    return m_db.remove<products>(condition);
}

db_status product_repository::update(int32_t id, const products &product)
{
    auto fields = orm::set(
        orm::set_field(&products::category_id, product.category_id),
        orm::set_field(&products::name, product.name),
        orm::set_field(&products::description, product.description),
        orm::set_field(&products::price, product.price),
        orm::set_field(&products::stock, product.stock)
    );

    auto condition = orm::where(&products::id, id);

    return m_db.update<products>(fields, condition);
}

db_status product_repository::create(const products &product)
{
    return m_db.insert<products>(product);
}
