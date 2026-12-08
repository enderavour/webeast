#ifndef CART_ITEMS_SERVICE_IMPL
#define CART_ITEMS_SERVICE_IMPL

#include "../../repositories/include/cart_items.hpp"
#include "../../include/orm/orm.hpp"
#include <optional>


class cart_items_service
{
public:
    cart_items_service(orm::database &db);
    db_status create(const cart_items &item);
    db_result<std::optional<cart_items>> get_by_id(int32_t id);
    db_result<std::vector<cart_items>> get_by_cart_id(int32_t cart_id);
    db_result<std::optional<cart_items>> get_by_cart_and_product(int32_t cart_id, int32_t product_id);
    db_status update_quantity(int32_t id, int32_t quantity);
    db_status remove(int32_t id);
    db_status remove_by_cart_id(int32_t cart_id);
private:
    carts_items_repository c_items_repo;
};

#endif
