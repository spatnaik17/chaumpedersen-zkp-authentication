#include "auth_server.hpp"
#include <iostream>
#include <cstdlib>
#include <string>

int main(int argc, char* argv[]) {
    std::string dbPath = "users.db";
    int port = 8080;
    int bits = 2048;
    bool predefined = true;

    // Parse command line arguments
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = std::atoi(argv[++i]);
        } else if (arg == "--db" && i + 1 < argc) {
            dbPath = argv[++i];
        } else if (arg == "--bits" && i + 1 < argc) {
            bits = std::atoi(argv[++i]);
        } else if (arg == "--params-mode" && i + 1 < argc) {
            std::string mode = argv[++i];
            predefined = (mode == "predefined");
        } else if (arg == "--help") {
            std::cout << "Usage: " << argv[0] << " [options]\n"
                      << "Options:\n"
                      << "  --port PORT    Server port (default: 8080)\n"
                      << "  --db PATH      Database path (default: users.db)\n"
                      << "  --bits BITS    Parameter size (2048 or 4096, default: 2048)\n"
                      << "  --params-mode MODE  'predefined' or 'generate' (default: predefined)\n"
                      << "  --help         Show this help message\n";
            return 0;
        }
    }

    try {
        server::AuthServer server(dbPath, port, bits, predefined);
        server.start();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
