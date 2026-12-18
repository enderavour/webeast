#include "models/create.hpp"
#include "include/loadsecret.hpp"
#include "models/carts.hpp"
#include "models/cart_items.hpp"
#include "models/categories.hpp"
#include "models/order_items.hpp"
#include "models/orders.hpp"
#include "models/products.hpp"
#include "models/users.hpp"

void models::create_all_tables(orm::database &db)
{
    db.create_table<carts>();
    db.create_table<cart_items>();
    db.create_table<categories>();
    db.create_table<order_items>();
    db.create_table<orders>();
    db.create_table<products>();
    db.create_table<users>();
}
