#ifndef VALIDATION_IMPL_H
#define VALIDATION_IMPL_H

#include <nlohmann/json.hpp>
#include <cstdint>
#include <limits>
#include <string>

namespace validation
{
    inline bool has_string(
        const nlohmann::json &body,
        const std::string &field
    )
    {
        return body.contains(field) && body[field].is_string();
    }

    inline bool has_integer(
        const nlohmann::json &body,
        const std::string &field
    )
    {
        return body.contains(field) && body[field].is_number_integer();
    }

    inline bool has_number(
        const nlohmann::json &body,
        const std::string &field
    )
    {
        return body.contains(field) && body[field].is_number();
    }

    inline bool is_positive_int32(const nlohmann::json &value)
    {
        if (!value.is_number_integer())
            return false;

        if (value.is_number_unsigned())
        {
            auto number = value.get<uint64_t>();
            return number > 0 && number <= std::numeric_limits<int32_t>::max();
        }

        auto number = value.get<int64_t>();
        return number > 0 && number <= std::numeric_limits<int64_t>::max();
    }
}

#endif