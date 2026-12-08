#include "include/categories.hpp"
#include <optional>

category_service::category_service(orm::database &db): m_repository(db) {}

db_result<std::vector<categories>> category_service::get_all()
{
    return m_repository.select_all();
}

db_result<std::optional<categories>> category_service::get_by_id(int32_t id)
{
    return m_repository.select_one(id);
}

db_status category_service::create(const categories &category)
{
    return m_repository.create(category);
}

db_status category_service::update(int32_t id, const categories &category)
{
    return m_repository.update(id, category);
}

db_status category_service::remove(int32_t id)
{
    return m_repository.remove(id);
}
