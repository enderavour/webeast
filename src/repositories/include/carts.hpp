#ifndef CARTS_REPOSITORY_IMPL
#define CARTS_REPOSITORY_IMPL

#include "../../include/orm/orm.hpp"
#include "../../models/carts.hpp"
#include <optional>


class carts_repository
{
public:
    explicit carts_repository(orm::database &db);

    db_status create(const carts &cart);
    db_result<std::optional<carts>> get_by_id(int32_t carts_id);
    db_result<std::optional<carts>> get_by_user_id(int32_t user_id);
    db_status remove(int32_t id);
    db_status remove_by_user_id(int32_t user_id);
private:
    orm::database &m_db;
};


#endif
