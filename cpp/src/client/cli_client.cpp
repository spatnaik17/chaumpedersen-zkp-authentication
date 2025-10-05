#include <httplib.h>
#include <nlohmann/json.hpp>
#include <iostream>
#include <string>
#include "../zkp/chaum_pedersen.hpp"
#include <sstream>

using json = nlohmann::json;

void printUsage(const char* progName) {
    std::cout << "Usage:\n"
              << "  " << progName << " register <username> <password> [--host HOST] [--port PORT]\n"
              << "  " << progName << " login <username> <password> [--host HOST] [--port PORT]\n"
              << "  " << progName << " verify <token> [--host HOST] [--port PORT]\n"
              << "\nOptions:\n"
              << "  --host HOST    Server host (default: localhost)\n"
              << "  --port PORT    Server port (default: 8080)\n";
}

static std::string intToHex(const CryptoPP::Integer& v) {
    size_t len = v.MinEncodedSize();
    std::string bytes(len, '\0');
    v.Encode(reinterpret_cast<CryptoPP::byte*>(&bytes[0]), len);
    static const char* hexdigits = "0123456789abcdef";
    std::string out; out.reserve(len*2);
    for (unsigned char ch : bytes) { out.push_back(hexdigits[(ch>>4)&0xF]); out.push_back(hexdigits[ch&0xF]); }
    size_t pos = out.find_first_not_of('0');
    if (pos == std::string::npos) return std::string("0");
    return out.substr(pos);
}

static CryptoPP::Integer hexToInt(const std::string& hex) {
    CryptoPP::Integer n; std::istringstream(hex) >> std::hex >> n; return n;
}

bool registerUser(const std::string& host, int port, const std::string& username, const std::string& password) {
    httplib::Client cli(host, port);

    // Fetch params
    auto pres = cli.Get("/params");
    if (!pres || pres->status != 200) {
        std::cerr << "Error: Failed to fetch params" << std::endl; return false;
    }
    auto pjson = nlohmann::json::parse(pres->body);
    zkp::ChaumPedersenZKP zkp;
    zkp.setParameters(pjson["p"], pjson["q"], pjson["g"], pjson["h"]);

    // Compute public keys client-side
    auto pk = zkp.registerUser(username, password);

    json body;
    body["username"] = username;
    body["y1"] = intToHex(pk.y1);
    body["y2"] = intToHex(pk.y2);
    body["salt"] = pk.salt;

    auto res = cli.Post("/register", body.dump(), "application/json");

    if (!res) {
        std::cerr << "Error: Failed to connect to server" << std::endl;
        return false;
    }

    if (res->status == 200) {
        auto response = json::parse(res->body);
        std::cout << "Success: " << response["message"] << std::endl;
        std::cout << "Username: " << response["username"] << std::endl;
        return true;
    } else {
        auto error = json::parse(res->body);
        std::cerr << "Error: " << error["error"] << std::endl;
        return false;
    }
}

bool loginUser(const std::string& host, int port, const std::string& username, const std::string& password) {
    httplib::Client cli(host, port);

    // Fetch params
    auto pres = cli.Get("/params");
    if (!pres || pres->status != 200) {
        std::cerr << "Error: Failed to fetch params" << std::endl; return false;
    }
    auto pjson = nlohmann::json::parse(pres->body);
    zkp::ChaumPedersenZKP zkp;
    zkp.setParameters(pjson["p"], pjson["q"], pjson["g"], pjson["h"]);

    // Request challenge
    json chalReq; chalReq["username"] = username;
    auto cres = cli.Post("/challenge", chalReq.dump(), "application/json");
    if (!cres || cres->status != 200) {
        std::cerr << "Error: Challenge failed" << std::endl; return false;
    }
    auto chall = nlohmann::json::parse(cres->body);

    CryptoPP::Integer y1 = hexToInt(chall["y1"]);
    CryptoPP::Integer y2 = hexToInt(chall["y2"]);
    std::string salt = chall["salt"];
    std::string nonce = chall["nonce"];

    auto proof = zkp.generateProof(username, password, salt, y1, y2, nonce);

    json body;
    body["username"] = username;
    body["a1"] = intToHex(proof.a1);
    body["a2"] = intToHex(proof.a2);
    body["s"] = intToHex(proof.s);
    body["nonce"] = nonce;

    auto res = cli.Post("/authenticate", body.dump(), "application/json");

    if (!res) {
        std::cerr << "Error: Failed to connect to server" << std::endl;
        return false;
    }

    if (res->status == 200) {
        auto response = json::parse(res->body);
        std::cout << "Success: " << response["message"] << std::endl;
        std::cout << "Token: " << response["token"] << std::endl;
        return true;
    } else {
        auto error = json::parse(res->body);
        std::cerr << "Error: " << error["error"] << std::endl;
        return false;
    }
}

bool verifyToken(const std::string& host, int port, const std::string& token) {
    httplib::Client cli(host, port);

    httplib::Headers headers = {
        {"Authorization", "Bearer " + token}
    };

    auto res = cli.Get("/verify", headers);

    if (!res) {
        std::cerr << "Error: Failed to connect to server" << std::endl;
        return false;
    }

    if (res->status == 200) {
        auto response = json::parse(res->body);
        std::cout << "Success: " << response["message"] << std::endl;
        std::cout << "Valid: " << (response["valid"] ? "true" : "false") << std::endl;
        return true;
    } else {
        auto error = json::parse(res->body);
        std::cerr << "Error: " << error["error"] << std::endl;
        return false;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    std::string command = argv[1];
    std::string host = "localhost";
    int port = 8080;

    // Parse optional arguments
    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--host" && i + 1 < argc) {
            host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            port = std::atoi(argv[++i]);
        }
    }

    if (command == "register") {
        if (argc < 4) {
            std::cerr << "Error: Missing username or password" << std::endl;
            printUsage(argv[0]);
            return 1;
        }

        std::string username = argv[2];
        std::string password = argv[3];

        return registerUser(host, port, username, password) ? 0 : 1;

    } else if (command == "login") {
        if (argc < 4) {
            std::cerr << "Error: Missing username or password" << std::endl;
            printUsage(argv[0]);
            return 1;
        }

        std::string username = argv[2];
        std::string password = argv[3];

        return loginUser(host, port, username, password) ? 0 : 1;

    } else if (command == "verify") {
        if (argc < 3) {
            std::cerr << "Error: Missing token" << std::endl;
            printUsage(argv[0]);
            return 1;
        }

        std::string token = argv[2];

        return verifyToken(host, port, token) ? 0 : 1;

    } else {
        std::cerr << "Error: Unknown command '" << command << "'" << std::endl;
        printUsage(argv[0]);
        return 1;
    }

    return 0;
}
