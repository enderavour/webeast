#ifndef USER_REPOSITORY_IMPL_H
#define USER_REPOSITORY_IMPL_H

#include "../../models/users.hpp"
#include <optional>

class user_repository
{
public:
    user_repository(orm::database &db);
    db_result<std::optional<users>> get_by_id(int32_t id);
    db_result<std::optional<users>> get_by_email(const std::string &email);

    db_status create(const users &user);
private:
    orm::database &m_db;
};

#endif