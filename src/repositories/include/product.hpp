#ifndef PRODUCT_REPOSITORY_IMPL_H
#define PRODUCT_REPOSITORY_IMPL_H

#include "../../include/orm/orm.hpp"
#include "../../models/create.hpp"
#include "../../models/products.hpp"

class product_repository
{
public:
    explicit product_repository(orm::database &db);

    db_result<std::vector<products>> select_all();

    db_result<std::optional<products>> select_by_id(int32_t id);

    db_status remove(int32_t id);

    db_status update(int32_t id, const products &product);

    db_status create(const products &product);
private:
    orm::database &m_db;
};


#endif
