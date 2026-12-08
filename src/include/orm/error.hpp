#ifndef ERROR_TYPE_ORM_IMPL
#define ERROR_TYPE_ORM_IMPL

#include <cstdint>
#include <string>
#include <expected>

enum class db_error_code
{
    connection_error,
    prepare_error,
    bind_error,
    execution_error,
    finalize_error,
    constraint_violation,
    unknown
};

struct db_error
{
    int32_t sqlite_error;
    std::string message;
    std::string sql;
};

template<typename T>
using db_result = std::expected<T, db_error>;


using db_status = std::expected<void, db_error>; // or the same as db_result<void>

#endif