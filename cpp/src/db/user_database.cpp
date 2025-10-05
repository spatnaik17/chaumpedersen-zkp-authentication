#include "user_database.hpp"
#include <stdexcept>
#include <sstream>
#include <iostream>

namespace db {

UserDatabase::UserDatabase(const std::string& dbPath) : db_(nullptr) {
    int rc = sqlite3_open(dbPath.c_str(), &db_);
    if (rc != SQLITE_OK) {
        std::string error = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        throw std::runtime_error("Failed to open database: " + error);
    }

    initializeDatabase();
}

UserDatabase::~UserDatabase() {
    if (db_) {
        sqlite3_close(db_);
    }
}

void UserDatabase::initializeDatabase() {
    const char* sql =
        "CREATE TABLE IF NOT EXISTS users ("
        "username TEXT PRIMARY KEY, "
        "y1 TEXT NOT NULL, "
        "y2 TEXT NOT NULL, "
        "salt TEXT NOT NULL"
        ");";

    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &errMsg);

    if (rc != SQLITE_OK) {
        std::string error = errMsg;
        sqlite3_free(errMsg);
        throw std::runtime_error("Failed to create table: " + error);
    }
}

std::string UserDatabase::integerToString(const Integer& num) {
    size_t len = num.MinEncodedSize();
    std::string bytes(len, '\0');
    num.Encode(reinterpret_cast<byte*>(&bytes[0]), len);
    static const char* hexdigits = "0123456789abcdef";
    std::string out; out.reserve(len*2);
    for (unsigned char ch : bytes) { out.push_back(hexdigits[(ch>>4)&0xF]); out.push_back(hexdigits[ch&0xF]); }
    size_t pos = out.find_first_not_of('0');
    if (pos == std::string::npos) return std::string("0");
    return out.substr(pos);
}

Integer UserDatabase::stringToInteger(const std::string& str) {
    // parse hex string into bytes
    std::string s = str;
    // Ensure even length
    if (s.size() % 2 == 1) s = "0" + s;
    std::string bytes; bytes.reserve(s.size()/2);
    for (size_t i=0;i<s.size();i+=2) {
        unsigned int byte;
        std::stringstream ss; ss << std::hex << s.substr(i,2);
        ss >> byte;
        bytes.push_back(static_cast<char>(byte & 0xFF));
    }
    return Integer(reinterpret_cast<const byte*>(bytes.data()), bytes.size());
}

void UserDatabase::createUser(const std::string& username, const Integer& y1,
                              const Integer& y2, const std::string& salt) {
    if (userExists(username)) {
        throw std::runtime_error("User already exists");
    }

    const char* sql = "INSERT INTO users (username, y1, y2, salt) VALUES (?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    int rc = sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement: " + std::string(sqlite3_errmsg(db_)));
    }

    std::string y1Str = integerToString(y1);
    std::string y2Str = integerToString(y2);

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, y1Str.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, y2Str.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, salt.c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        throw std::runtime_error("Failed to insert user: " + std::string(sqlite3_errmsg(db_)));
    }
}

std::optional<UserData> UserDatabase::getUser(const std::string& username) {
    const char* sql = "SELECT username, y1, y2, salt FROM users WHERE username = ?;";
    sqlite3_stmt* stmt;

    int rc = sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement: " + std::string(sqlite3_errmsg(db_)));
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);

    if (rc == SQLITE_ROW) {
        UserData data;
        data.username = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        data.y1 = stringToInteger(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        data.y2 = stringToInteger(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2)));
        data.salt = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));

        sqlite3_finalize(stmt);
        return data;
    }

    sqlite3_finalize(stmt);
    return std::nullopt;
}

bool UserDatabase::userExists(const std::string& username) {
    const char* sql = "SELECT 1 FROM users WHERE username = ? LIMIT 1;";
    sqlite3_stmt* stmt;

    int rc = sqlite3_prepare_v2(db_, sql, -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {
        throw std::runtime_error("Failed to prepare statement: " + std::string(sqlite3_errmsg(db_)));
    }

    sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);

    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    return (rc == SQLITE_ROW);
}

} // namespace db
