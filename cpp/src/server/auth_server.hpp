#ifndef AUTH_SERVER_HPP
#define AUTH_SERVER_HPP

#include "../zkp/chaum_pedersen.hpp"
#include "../db/user_database.hpp"
#include <string>
#include <unordered_map>
#include <mutex>
#include <memory>
#include <cstdint>

namespace server {

struct Session {
    std::string username;
    uint64_t expiryTime;
};

struct NonceInfo {
    std::string username;
    uint64_t expiresAt;
    bool used;
};

class AuthServer {
public:
    AuthServer(const std::string& dbPath, int port, int bits = 2048, bool predefined = true);

    void start();
    void stop();

private:
    std::unique_ptr<zkp::ChaumPedersenZKP> zkp_;
    std::unique_ptr<db::UserDatabase> db_;
    int port_;
    int bits_;
    bool predefined_;

    std::unordered_map<std::string, Session> sessions_;
    std::mutex sessionMutex_;

    std::unordered_map<std::string, NonceInfo> nonces_;
    std::mutex nonceMutex_;

    std::string generateSessionToken();
    std::string generateNonce();
    void createSession(const std::string& username, const std::string& token);
    bool validateSession(const std::string& token);
    void cleanExpiredSessions();
};

} // namespace server

#endif // AUTH_SERVER_HPP
