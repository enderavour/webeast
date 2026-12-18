#ifndef MODEL_DEFS_INC_H
#define MODEL_DEFS_INC_H

#include "../include/orm/database.hpp"

namespace models
{
    void create_all_tables(orm::database &db);
};

#endif
