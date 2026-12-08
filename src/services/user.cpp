#include "include/user.hpp"

user_service::user_service(orm::database &db): m_repository(db) {}

db_result<std::optional<users>> user_service::get_by_id(int32_t id)
{
    return m_repository.get_by_id(id);
}

db_result<std::optional<users>> user_service::get_by_email(const std::string &email)
{
    return m_repository.get_by_email(email);
}

db_status user_service::create(const users &user)
{
    return m_repository.create(user);
}
