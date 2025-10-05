#include "auth_server.hpp"
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <cryptopp/hex.h>
#include <cryptopp/osrng.h>
#include <iostream>
#include <sstream>
#include <chrono>

using json = nlohmann::json;
using namespace CryptoPP;

namespace server {

AuthServer::AuthServer(const std::string& dbPath, int port, int bits, bool predefined)
    : zkp_(std::make_unique<zkp::ChaumPedersenZKP>(bits, predefined)),
      db_(std::make_unique<db::UserDatabase>(dbPath)),
      port_(port), bits_(bits), predefined_(predefined) {
}

std::string AuthServer::generateSessionToken() {
    AutoSeededRandomPool rng;
    byte token[32];
    rng.GenerateBlock(token, sizeof(token));

    std::string encoded;
    HexEncoder encoder(new StringSink(encoded));
    encoder.Put(token, sizeof(token));
    encoder.MessageEnd();

    return encoded;
}

std::string AuthServer::generateNonce() {
    AutoSeededRandomPool rng;
    byte token[32];
    rng.GenerateBlock(token, sizeof(token));

    std::string encoded;
    HexEncoder encoder(new StringSink(encoded));
    encoder.Put(token, sizeof(token));
    encoder.MessageEnd();

    return encoded;
}

void AuthServer::createSession(const std::string& username, const std::string& token) {
    std::lock_guard<std::mutex> lock(sessionMutex_);

    auto now = std::chrono::system_clock::now();
    auto expiryTime = std::chrono::duration_cast<std::chrono::seconds>(
        now.time_since_epoch()).count() + 3600;  // 1 hour expiry

    Session session;
    session.username = username;
    session.expiryTime = static_cast<uint64_t>(expiryTime);

    sessions_[token] = session;
}

bool AuthServer::validateSession(const std::string& token) {
    std::lock_guard<std::mutex> lock(sessionMutex_);

    auto it = sessions_.find(token);
    if (it == sessions_.end()) {
        return false;
    }

    auto now = std::chrono::system_clock::now();
    auto currentTime = std::chrono::duration_cast<std::chrono::seconds>(
        now.time_since_epoch()).count();

    if (currentTime > static_cast<int64_t>(it->second.expiryTime)) {
        sessions_.erase(it);
        return false;
    }

    return true;
}

void AuthServer::cleanExpiredSessions() {
    std::lock_guard<std::mutex> lock(sessionMutex_);

    auto now = std::chrono::system_clock::now();
    auto currentTime = std::chrono::duration_cast<std::chrono::seconds>(
        now.time_since_epoch()).count();

    for (auto it = sessions_.begin(); it != sessions_.end();) {
        if (currentTime > static_cast<int64_t>(it->second.expiryTime)) {
            it = sessions_.erase(it);
        } else {
            ++it;
        }
    }
}

void AuthServer::start() {
    httplib::Server svr;

    // GET /params - Return group parameters
    svr.Get("/params", [this](const httplib::Request&, httplib::Response& res) {
        json response;
        // Helpers to hex
        auto toHex = [](const Integer& v) {
            size_t len = v.MinEncodedSize();
            std::string bytes(len, '\0');
            v.Encode(reinterpret_cast<byte*>(&bytes[0]), len);
            static const char* hexdigits = "0123456789abcdef";
            std::string out;
            out.reserve(len * 2);
            for (unsigned char ch : bytes) {
                out.push_back(hexdigits[(ch >> 4) & 0xF]);
                out.push_back(hexdigits[ch & 0xF]);
            }
            size_t pos = out.find_first_not_of('0');
            if (pos == std::string::npos) return std::string("0");
            return out.substr(pos);
        };
        response["p"] = toHex(zkp_->getP());
        // compute q = (p - 1)/2
        Integer q = (zkp_->getP() - 1) / 2;
        response["q"] = toHex(q);
        response["g"] = toHex(zkp_->getG());
        response["h"] = toHex(zkp_->getH());
        response["bits"] = bits_;
        response["mode"] = predefined_ ? "predefined" : "generate";
        res.status = 200;
        res.set_content(response.dump(), "application/json");
    });

    // POST /register - Register new user (client-side generated keys)
    svr.Post("/register", [this](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);

            if (!body.contains("username") || !body.contains("y1") || !body.contains("y2") || !body.contains("salt")) {
                res.status = 400;
                res.set_content("{\"error\": \"Missing username, y1, y2, or salt\"}", "application/json");
                return;
            }

            std::string username = body["username"];
            std::string y1_hex = body["y1"];
            std::string y2_hex = body["y2"];
            std::string salt = body["salt"];

            if (db_->userExists(username)) {
                res.status = 409;
                res.set_content("{\"error\": \"User already exists\"}", "application/json");
                return;
            }

            auto hexToInt = [](const std::string& hex) {
                std::string s = hex;
                if (s.size() % 2 == 1) s = "0" + s;
                std::string bytes; bytes.reserve(s.size()/2);
                for (size_t i=0;i<s.size();i+=2) {
                    unsigned int byte; std::stringstream ss; ss << std::hex << s.substr(i,2); ss >> byte;
                    bytes.push_back(static_cast<char>(byte & 0xFF));
                }
                return Integer(reinterpret_cast<const byte*>(bytes.data()), bytes.size());
            };
            Integer y1 = hexToInt(y1_hex);
            Integer y2 = hexToInt(y2_hex);
            db_->createUser(username, y1, y2, salt);

            json response;
            response["message"] = "User registered successfully";
            response["username"] = username;

            res.status = 200;
            res.set_content(response.dump(), "application/json");

        } catch (const std::exception& e) {
            res.status = 400;
            json error;
            error["error"] = e.what();
            res.set_content(error.dump(), "application/json");
        }
    });

    // POST /challenge - Issue a nonce and return user public data
    svr.Post("/challenge", [this](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);

            if (!body.contains("username")) {
                res.status = 400;
                res.set_content("{\"error\": \"Missing username\"}", "application/json");
                return;
            }

            std::string username = body["username"];
            auto userData = db_->getUser(username);
            if (!userData) {
                res.status = 404;
                res.set_content("{\"error\": \"User not found\"}", "application/json");
                return;
            }

            std::string nonce = generateNonce();
            auto now = std::chrono::system_clock::now();
            auto expires = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count() + 300;
            {
                std::lock_guard<std::mutex> lock(nonceMutex_);
                nonces_[nonce] = NonceInfo{username, static_cast<uint64_t>(expires), false};
            }

            // Return hex representations
            auto toHex = [](const Integer& v) {
                size_t len = v.MinEncodedSize();
                std::string bytes(len, '\0');
                v.Encode(reinterpret_cast<byte*>(&bytes[0]), len);
                static const char* hexdigits = "0123456789abcdef";
                std::string out;
                out.reserve(len * 2);
                for (unsigned char ch : bytes) {
                    out.push_back(hexdigits[(ch >> 4) & 0xF]);
                    out.push_back(hexdigits[ch & 0xF]);
                }
                size_t pos = out.find_first_not_of('0');
                if (pos == std::string::npos) return std::string("0");
                return out.substr(pos);
            };

            json response;
            response["username"] = username;
            response["y1"] = toHex(userData->y1);
            response["y2"] = toHex(userData->y2);
            response["salt"] = userData->salt;
            response["nonce"] = nonce;
            response["expires_at"] = expires;

            res.status = 200;
            res.set_content(response.dump(), "application/json");

        } catch (const std::exception& e) {
            res.status = 400;
            json error;
            error["error"] = e.what();
            res.set_content(error.dump(), "application/json");
        }
    });

    // POST /authenticate - Verify proof and create session
    svr.Post("/authenticate", [this](const httplib::Request& req, httplib::Response& res) {
        try {
            auto body = json::parse(req.body);

            if (!body.contains("username") || !body.contains("a1") || !body.contains("a2") || !body.contains("s") || !body.contains("nonce")) {
                res.status = 400;
                res.set_content("{\"error\": \"Missing username, a1, a2, s, or nonce\"}", "application/json");
                return;
            }

            std::string username = body["username"];
            std::string a1_hex = body["a1"];
            std::string a2_hex = body["a2"];
            std::string s_hex = body["s"];
            std::string nonce = body["nonce"];

            // Validate nonce
            {
                std::lock_guard<std::mutex> lock(nonceMutex_);
                auto it = nonces_.find(nonce);
                if (it == nonces_.end() || it->second.username != username) {
                    res.status = 401;
                    res.set_content("{\"error\": \"Invalid nonce\"}", "application/json");
                    return;
                }
                auto now = std::chrono::system_clock::now();
                auto current = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
                if (it->second.used || current > static_cast<int64_t>(it->second.expiresAt)) {
                    res.status = 401;
                    res.set_content("{\"error\": \"Expired or used nonce\"}", "application/json");
                    return;
                }
            }

            auto userData = db_->getUser(username);
            if (!userData) {
                res.status = 401;
                res.set_content("{\"error\": \"Invalid credentials\"}", "application/json");
                return;
            }

            // Parse proof from hex
            Integer a1; std::istringstream(a1_hex) >> std::hex >> a1;
            Integer a2; std::istringstream(a2_hex) >> std::hex >> a2;
            Integer s;  std::istringstream(s_hex)  >> std::hex >> s;

            zkp::Proof proof;
            proof.a1 = a1;
            proof.a2 = a2;
            proof.s  = s;
            proof.timestamp = 0;

            if (!zkp_->verifyProof(proof, userData->y1, userData->y2, nonce)) {
                res.status = 401;
                res.set_content("{\"error\": \"Authentication failed\"}", "application/json");
                return;
            }

            // Mark nonce used
            {
                std::lock_guard<std::mutex> lock(nonceMutex_);
                nonces_[nonce].used = true;
            }

            std::string token = generateSessionToken();
            createSession(username, token);

            json response;
            response["message"] = "Authentication successful";
            response["token"] = token;
            response["username"] = username;

            res.status = 200;
            res.set_content(response.dump(), "application/json");

        } catch (const std::exception& e) {
            res.status = 400;
            json error;
            error["error"] = e.what();
            res.set_content(error.dump(), "application/json");
        }
    });

    // GET /verify - Verify session token
    svr.Get("/verify", [this](const httplib::Request& req, httplib::Response& res) {
        try {
            if (!req.has_header("Authorization")) {
                res.status = 401;
                res.set_content("{\"error\": \"Missing authorization header\"}", "application/json");
                return;
            }

            std::string authHeader = req.get_header_value("Authorization");
            std::string token;

            if (authHeader.find("Bearer ") == 0) {
                token = authHeader.substr(7);
            } else {
                token = authHeader;
            }

            cleanExpiredSessions();

            if (validateSession(token)) {
                json response;
                response["valid"] = true;
                response["message"] = "Session is valid";

                res.status = 200;
                res.set_content(response.dump(), "application/json");
            } else {
                res.status = 401;
                res.set_content("{\"valid\": false, \"error\": \"Invalid or expired session\"}", "application/json");
            }

        } catch (const std::exception& e) {
            res.status = 400;
            json error;
            error["error"] = e.what();
            res.set_content(error.dump(), "application/json");
        }
    });

    std::cout << "Server starting on port " << port_ << "..." << std::endl;
    svr.listen("0.0.0.0", port_);
}

void AuthServer::stop() {
    // Server stop is handled by terminating the listen call
}

} // namespace server
