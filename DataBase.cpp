#include "DataBase.h"
#include <string>
#include <vector>
#include <sqlite3.h>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <bcrypt.h>

#pragma comment(lib, "bcrypt.lib")

sqlite3* db;

// ---------- параметры хэширования ----------
static const ULONG  SALT_SIZE  = 16;      // 128 бит соли
static const ULONG  HASH_SIZE  = 32;      // 256 бит хэша
static const ULONGLONG PBKDF2_ITERATIONS = 100000;

// ---------- вспомогательные функции ----------
static std::string toHex(const std::vector<unsigned char>& data) {
    static const char* digits = "0123456789abcdef";
    std::string out;
    out.reserve(data.size() * 2);
    for (unsigned char b : data) {
        out.push_back(digits[b >> 4]);
        out.push_back(digits[b & 0x0F]);
    }
    return out;
}

// Случайная соль из системного криптографического ГСЧ
static bool generateSalt(std::vector<unsigned char>& salt) {
    salt.resize(SALT_SIZE);
    NTSTATUS st = BCryptGenRandom(nullptr, salt.data(), SALT_SIZE, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    return st == 0;
}

// PBKDF2-HMAC-SHA256(password, salt) -> hex-строка
static bool hashPassword(const std::string& password,
                         const std::vector<unsigned char>& salt,
                         std::string& hashHex) {
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    NTSTATUS st = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr,
                                              BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if (st != 0) return false;

    std::vector<unsigned char> hash(HASH_SIZE);
    st = BCryptDeriveKeyPBKDF2(hAlg,
                               (PUCHAR)password.data(), (ULONG)password.size(),
                               (PUCHAR)salt.data(), (ULONG)salt.size(),
                               PBKDF2_ITERATIONS,
                               hash.data(), (ULONG)hash.size(), 0);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    if (st != 0) return false;

    hashHex = toHex(hash);
    return true;
}

static std::vector<unsigned char> fromHex(const std::string& hex) {
    std::vector<unsigned char> out;
    auto val = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (size_t i = 0; i + 1 < hex.size(); i += 2) {
        int hi = val(hex[i]), lo = val(hex[i + 1]);
        if (hi < 0 || lo < 0) return {};
        out.push_back((unsigned char)((hi << 4) | lo));
    }
    return out;
}

// Сравнение за постоянное время (защита от timing-атак)
static bool constantTimeEquals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    unsigned char diff = 0;
    for (size_t i = 0; i < a.size(); ++i) diff |= (unsigned char)(a[i] ^ b[i]);
    return diff == 0;
}

// ---------- работа с БД ----------
int openDB() {
    int result = sqlite3_open("db", &db);
    return result;
}

int createTable() {
    // Вместо PASSWORD теперь SALT и HASH
    std::string sql = "CREATE TABLE IF NOT EXISTS USERS("
                      "ID INTEGER PRIMARY KEY AUTOINCREMENT, "
                      "LOGIN TEXT NOT NULL UNIQUE, "
                      "SALT TEXT NOT NULL, "
                      "HASH TEXT NOT NULL);";
    int result = sqlite3_exec(db, sql.c_str(), nullptr, nullptr, nullptr);
    return result;
}

int checkAuth(const std::string& username, const std::string& password, std::string& response) {
    std::string findsql = "SELECT SALT, HASH FROM USERS WHERE LOGIN = ?";
    sqlite3_stmt* stmt;
    int result = sqlite3_prepare_v2(db, findsql.c_str(), -1, &stmt, nullptr);
    if (result != SQLITE_OK) {
        response = "Database error";
        return result;
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    result = sqlite3_step(stmt);

    if (result == SQLITE_ROW) {
        // Пользователь есть: берём его соль, хэшируем введённый пароль и сравниваем
        const char* saltText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        const char* hashText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        std::string storedSalt = saltText ? saltText : "";
        std::string storedHash = hashText ? hashText : "";
        sqlite3_finalize(stmt);

        std::vector<unsigned char> salt = fromHex(storedSalt);
        std::string computedHash;
        if (salt.empty() || !hashPassword(password, salt, computedHash)) {
            response = "Hash error";
            return -1;
        }

        if (constantTimeEquals(computedHash, storedHash)) {
            response = "Success";
        } else {
            response = "Wrong password";
        }
    } else {
        sqlite3_finalize(stmt);

        // Нового пользователя регистрируем: генерируем соль и считаем хэш
        std::vector<unsigned char> salt;
        std::string hashHex;
        if (!generateSalt(salt) || !hashPassword(password, salt, hashHex)) {
            response = "Hash error";
            return -1;
        }

        std::string insertSql = "INSERT INTO USERS(LOGIN, SALT, HASH) VALUES (?,?,?)";
        sqlite3_stmt* insertStmt;
        result = sqlite3_prepare_v2(db, insertSql.c_str(), -1, &insertStmt, nullptr);
        if (result != SQLITE_OK) {
            response = "Database error";
            return result;
        }

        std::string saltHex = toHex(salt);
        sqlite3_bind_text(insertStmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(insertStmt, 2, saltHex.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(insertStmt, 3, hashHex.c_str(), -1, SQLITE_TRANSIENT);

        result = sqlite3_step(insertStmt);
        sqlite3_finalize(insertStmt);

        if (result != SQLITE_DONE) {
            response = "Registration failed";
            return result;
        }
        response = "Registered";
    }
    return 0;
}
