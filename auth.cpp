#include "auth.h"

#include <array>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <random>

namespace smartcar {
namespace {

constexpr int kIterations = 100000;
constexpr std::size_t kMinPasswordLength = 8;
constexpr std::size_t kMaxPasswordLength = 128;

using Digest = std::array<std::uint8_t, 32>;

std::uint32_t rotr(std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }

Digest sha256(const std::string& data) {
    static const std::uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4,
        0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe,
        0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f,
        0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
        0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc,
        0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
        0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116,
        0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7,
        0xc67178f2};
    std::uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                          0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

    std::string msg = data;
    const std::uint64_t bits = static_cast<std::uint64_t>(data.size()) * 8;
    msg += static_cast<char>(0x80);
    while (msg.size() % 64 != 56) msg += '\0';
    for (int shift = 56; shift >= 0; shift -= 8) msg += static_cast<char>((bits >> shift) & 0xff);

    for (std::size_t offset = 0; offset < msg.size(); offset += 64) {
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i) {
            w[i] = 0;
            for (int j = 0; j < 4; ++j) {
                w[i] = (w[i] << 8) | static_cast<std::uint8_t>(msg[offset + i * 4 + j]);
            }
        }
        for (int i = 16; i < 64; ++i) {
            std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3];
        std::uint32_t e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            std::uint32_t s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            std::uint32_t t1 = hh + s1 + ((e & f) ^ (~e & g)) + k[i] + w[i];
            std::uint32_t s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            std::uint32_t t2 = s0 + ((a & b) ^ (a & c) ^ (b & c));
            hh = g;
            g = f;
            f = e;
            e = d + t1;
            d = c;
            c = b;
            b = a;
            a = t1 + t2;
        }
        const std::uint32_t v[8] = {a, b, c, d, e, f, g, hh};
        for (int i = 0; i < 8; ++i) h[i] += v[i];
    }

    Digest out{};
    for (int i = 0; i < 32; ++i) {
        out[i] = static_cast<std::uint8_t>(h[i / 4] >> (24 - 8 * (i % 4)));
    }
    return out;
}

std::string toHex(const Digest& digest) {
    static const char* hex = "0123456789abcdef";
    std::string out;
    for (std::uint8_t byte : digest) {
        out += hex[byte >> 4];
        out += hex[byte & 0x0f];
    }
    return out;
}

std::string asString(const Digest& digest) { return std::string(digest.begin(), digest.end()); }

Digest hmacSha256(std::string key, const std::string& message) {
    if (key.size() > 64) key = asString(sha256(key));
    key.resize(64, '\0');
    std::string inner = key;
    std::string outer = key;
    for (int i = 0; i < 64; ++i) {
        inner[i] = static_cast<char>(inner[i] ^ 0x36);
        outer[i] = static_cast<char>(outer[i] ^ 0x5c);
    }
    return sha256(outer + asString(sha256(inner + message)));
}

std::string randomSaltHex() {
    // std::random_device quality depends on the platform; see README.
    std::random_device device;
    std::uniform_int_distribution<int> digit(0, 15);
    std::string salt;
    for (int i = 0; i < 32; ++i) salt += "0123456789abcdef"[digit(device)];
    return salt;
}

bool constantTimeEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < a.size(); ++i) {
        diff = static_cast<unsigned char>(diff | (a[i] ^ b[i]));
    }
    return diff == 0;
}

std::string toLower(std::string text) {
    for (char& c : text) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return text;
}

bool isAsciiAlnum(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

}  // namespace

bool isValidEmail(const std::string& email) {
    if (email.size() > 254) return false;
    const std::size_t at = email.find('@');
    if (at == std::string::npos || at == 0 || at != email.rfind('@')) return false;
    const std::string local = email.substr(0, at);
    const std::string domain = email.substr(at + 1);
    if (local.size() > 64 || domain.find('.') == std::string::npos) return false;

    auto dotsOk = [](const std::string& part) {
        return !part.empty() && part.front() != '.' && part.back() != '.' &&
               part.find("..") == std::string::npos;
    };
    if (!dotsOk(local) || !dotsOk(domain)) return false;

    for (char c : local) {
        if (!isAsciiAlnum(c) && std::string("._%+-").find(c) == std::string::npos) return false;
    }
    for (char c : domain) {
        if (!isAsciiAlnum(c) && c != '.' && c != '-') return false;
    }
    return domain.front() != '-' && domain.back() != '-';
}

std::string sha256Hex(const std::string& data) { return toHex(sha256(data)); }

std::string pbkdf2Sha256Hex(const std::string& password, const std::string& salt, int iterations) {
    Digest u = hmacSha256(password, salt + std::string("\0\0\0\1", 4));
    Digest result = u;
    for (int i = 1; i < iterations; ++i) {
        u = hmacSha256(password, asString(u));
        for (std::size_t j = 0; j < result.size(); ++j) result[j] ^= u[j];
    }
    return toHex(result);
}

std::string hashPassword(const std::string& password) {
    const std::string salt = randomSaltHex();
    return "pbkdf2$" + std::to_string(kIterations) + "$" + salt + "$" +
           pbkdf2Sha256Hex(password, salt, kIterations);
}

bool verifyPassword(const std::string& password, const std::string& stored) {
    const std::string prefix = "pbkdf2$";
    if (stored.compare(0, prefix.size(), prefix) != 0) return false;
    const std::size_t second = stored.find('$', prefix.size());
    if (second == std::string::npos) return false;
    const std::size_t third = stored.find('$', second + 1);
    if (third == std::string::npos) return false;

    int iterations = 0;
    const char* first = stored.data() + prefix.size();
    const char* last = stored.data() + second;
    auto parsed = std::from_chars(first, last, iterations);
    if (parsed.ec != std::errc() || parsed.ptr != last || iterations < 1 ||
        iterations > 10000000) {
        return false;
    }
    const std::string salt = stored.substr(second + 1, third - second - 1);
    return constantTimeEquals(pbkdf2Sha256Hex(password, salt, iterations),
                              stored.substr(third + 1));
}

OpResult AuthService::registerUser(const std::string& name, const std::string& email,
                                   const std::string& password) {
    if (name.find_first_not_of(" \t\r\n") == std::string::npos) {
        return OpResult::failure("Name is required.");
    }
    if (!isValidEmail(email)) return OpResult::failure("Invalid email address.");
    if (password.size() < kMinPasswordLength || password.size() > kMaxPasswordLength) {
        return OpResult::failure("Password must be 8 to 128 characters.");
    }
    User user;
    user.name = name;
    user.email = toLower(email);
    user.passwordHash = hashPassword(password);
    return db_.createUser(user);
}

std::optional<User> AuthService::login(const std::string& email,
                                       const std::string& password) const {
    if (password.size() > kMaxPasswordLength) return std::nullopt;
    auto user = db_.findUserByEmail(toLower(email));
    if (!user || !verifyPassword(password, user->passwordHash)) return std::nullopt;
    return user;
}

}  // namespace smartcar
