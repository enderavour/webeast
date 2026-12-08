#ifndef CATEGORIES_SERVICE_IMPL
#define CATEGORIES_SERVICE_IMPL

#include "../../repositories/include/categories.hpp"
#include <optional>

class category_service
{
public:
    explicit category_service(orm::database &db);

    db_result<std::vector<categories>> get_all();

    db_result<std::optional<categories>> get_by_id(int32_t id);

    db_status update(int32_t id, const categories &category);

    db_status create(const categories &category);

    db_status remove(int32_t id);
private:
    category_repository m_repository;
};

#endif
