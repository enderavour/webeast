#ifndef PRODUCT_SERVICE_IMPL
#define PRODUCT_SERVICE_IMPL

#include "../../repositories/include/product.hpp"
#include "../../include/orm/orm.hpp"
#include <optional>

class product_service
{
public:
    explicit product_service(orm::database &db);

    db_result<std::vector<products>> get_all();

    db_result<std::optional<products>> get_by_id(int32_t id);

    db_status update(int32_t id, const products &product);

    db_status remove(int32_t id);

    db_status create(const products &product);
private:
    product_repository m_repository;
};

#endif
