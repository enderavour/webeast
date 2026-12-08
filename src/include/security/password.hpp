#ifndef PASSWORD_IMPL
#define PASSWORD_IMPL

#include <string>

namespace security
{
    std::string hash_password(const std::string &password);

    bool verify_password(const std::string &password, const std::string &password_hash);
}

#endif