#pragma once

#include <optional>
#include <string>

#include "db.h"

namespace smartcar {

bool isValidEmail(const std::string& email);

// SHA-256 digest as lowercase hex.
std::string sha256Hex(const std::string& data);

// PBKDF2-HMAC-SHA256 (one 32-byte block) as lowercase hex.
std::string pbkdf2Sha256Hex(const std::string& password, const std::string& salt, int iterations);

// Stored format: pbkdf2$<iterations>$<salt>$<hash>
std::string hashPassword(const std::string& password);
bool verifyPassword(const std::string& password, const std::string& stored);

class AuthService {
public:
    explicit AuthService(Database& db) : db_(db) {}

    OpResult registerUser(const std::string& name, const std::string& email,
                          const std::string& password);

    // Returns the user on success. Does not reveal which field was wrong.
    std::optional<User> login(const std::string& email, const std::string& password) const;

private:
    Database& db_;
};

}  // namespace smartcar
