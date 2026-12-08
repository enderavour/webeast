#include "include/categories.hpp"

category_repository::category_repository(orm::database &db): m_db(db) {}

db_result<std::vector<categories>> category_repository::select_all()
{
    return m_db.select_all<categories>();
}

db_result<std::optional<categories>> category_repository::select_one(int32_t id)
{
    auto condition = orm::where(&categories::id, id);
    auto selected_categories = m_db.select<categories>(condition);

    if (!selected_categories)
        return std::unexpected(selected_categories.error());

    if (selected_categories->empty())
        return std::nullopt;

    return selected_categories->front();
}

db_status category_repository::create(const categories &category)
{
    return m_db.insert<categories>(category);
}

db_status category_repository::update(int32_t id, const categories &category)
{
    auto fields = orm::set(
        orm::set_field(&categories::name, category.name),
        orm::set_field(&categories::description, category.description)
    );

    auto update_field = orm::where(&categories::id, id);

    return m_db.update<categories>(fields, update_field);
}

db_status category_repository::remove(int32_t id)
{
    auto condition = orm::where(&categories::id, id);

    return m_db.remove<categories>(condition);
}
