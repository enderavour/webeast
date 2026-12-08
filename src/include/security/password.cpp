#include "password.hpp"

#include <sodium.h>
#include <stdexcept>

namespace security 
{
    std::string hash_password(const std::string &password)
    {
        char hash[crypto_pwhash_STRBYTES];

        if (crypto_pwhash_str(
            hash,
            password.c_str(),
            password.size(),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE
        ) != 0)
        {
            throw std::runtime_error("Password hashing failed");
        }

        return std::string(hash);
    }

    bool verify_password(const std::string &password, const std::string &password_hash)
    {
        return crypto_pwhash_str_verify(password_hash.c_str(), password.c_str(), password.size()) == 0;
    }
}