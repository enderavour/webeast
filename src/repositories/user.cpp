#include "include/user.hpp"

user_repository::user_repository(orm::database &db): m_db(db) {}

db_result<std::optional<users>> user_repository::get_by_id(int32_t id)
{
    auto cond = orm::where(&users::id, id);
    auto result = m_db.select<users>(cond);

    if (!result)
        return std::unexpected(result.error());

    if (result->empty())
        return std::nullopt;

    return std::move(result->front());
}

db_result<std::optional<users>> user_repository::get_by_email(const std::string &email)
{
    auto cond = orm::where(&users::email, email);
    auto result = m_db.select<users>(cond);

    if (!result)
        return std::unexpected(result.error());

    if (result->empty())
        return std::nullopt;

    return std::move(result->front());
}

db_status user_repository::create(const users &user)
{
    return m_db.insert<users>(user);
}
