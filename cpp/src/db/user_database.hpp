#ifndef USER_DATABASE_HPP
#define USER_DATABASE_HPP

#include <sqlite3.h>
#include <string>
#include <cryptopp/integer.h>
#include <optional>

using CryptoPP::Integer;

namespace db {

struct UserData {
    std::string username;
    Integer y1;
    Integer y2;
    std::string salt;
};

class UserDatabase {
public:
    explicit UserDatabase(const std::string& dbPath);
    ~UserDatabase();

    UserDatabase(const UserDatabase&) = delete;
    UserDatabase& operator=(const UserDatabase&) = delete;

    void createUser(const std::string& username, const Integer& y1,
                   const Integer& y2, const std::string& salt);

    std::optional<UserData> getUser(const std::string& username);

    bool userExists(const std::string& username);

private:
    sqlite3* db_;

    void initializeDatabase();
    std::string integerToString(const Integer& num);
    Integer stringToInteger(const std::string& str);
};

} // namespace db

#endif // USER_DATABASE_HPP
