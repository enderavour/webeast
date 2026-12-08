#ifndef CARTS_MODEL_SERVICE_IMPL
#define CARTS_MODEL_SERVICE_IMPL

#include "../../repositories/include/carts.hpp"

class carts_service
{
public:
    carts_service(orm::database &db);
    db_status create(const carts &cart);
    db_result<std::optional<carts>> get_by_id(int32_t carts_id);
    db_result<std::optional<carts>> get_by_user_id(int32_t user_id);
    db_status remove(int32_t id);
    db_status remove_by_user_id(int32_t user_id);
private:
    carts_repository _carts_repo;
};

#endif
