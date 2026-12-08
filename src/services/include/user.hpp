#ifndef USER_SERVICE_IMPL_H
#define USER_SERVICE_IMPL_H

#include "../../repositories/include/user.hpp"
#include "../../include/orm/orm.hpp"
#include <optional>

class user_service
{
public:
    user_service(orm::database &db);
    db_result<std::optional<users>> get_by_id(int32_t id);
    db_result<std::optional<users>> get_by_email(const std::string &email);

    db_status create(const users &user);
private:
    user_repository m_repository;
};


#endif