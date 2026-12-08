#ifndef CATEGORY_REPOSITORY_IMPL
#define CATEGORY_REPOSITORY_IMPL

#include "../../include/orm/orm.hpp"
#include "../../models/categories.hpp"
#include "../../models/create.hpp"
#include <vector>
#include <optional>

class category_repository
{
public:
    explicit category_repository(orm::database &db);
    db_result<std::vector<categories>> select_all();
    db_result<std::optional<categories>> select_one(int32_t id);

    db_status update(int32_t id, const categories &category);

    db_status create(const categories &category);

    db_status remove(int32_t id);
private:
    orm::database &m_db;
};


#endif
