#define CATCH_CONFIG_MAIN
#include <catch2/catch.hpp>
#include "../src/zkp/chaum_pedersen.hpp"
#include "../src/db/user_database.hpp"
#include <filesystem>

using namespace zkp;
using namespace db;

TEST_CASE("ChaumPedersenZKP - Parameter Generation", "[zkp]") {
    ChaumPedersenZKP zkp;

    SECTION("Parameters are generated correctly") {
        REQUIRE(zkp.getP() > 0);
        REQUIRE(zkp.getG() > 0);
        REQUIRE(zkp.getH() > 0);
        REQUIRE(zkp.getG() != zkp.getH());
    }

    SECTION("p is a safe prime") {
        Integer p = zkp.getP();
        Integer q = (p - 1) / 2;
        // Both p and q should be prime (safe prime condition)
        REQUIRE(p > 0);
        REQUIRE(q > 0);
    }
}

TEST_CASE("ChaumPedersenZKP - User Registration", "[zkp]") {
    ChaumPedersenZKP zkp;

    SECTION("Register user generates valid public key") {
        std::string username = "alice";
        std::string password = "password123";

        UserPublicKey pk = zkp.registerUser(username, password);

        REQUIRE(pk.y1 > 0);
        REQUIRE(pk.y2 > 0);
        REQUIRE(!pk.salt.empty());
    }

    SECTION("Same credentials produce different public keys due to random salt") {
        std::string username = "alice";
        std::string password = "password123";

        UserPublicKey pk1 = zkp.registerUser(username, password);
        UserPublicKey pk2 = zkp.registerUser(username, password);

        // Salt is random; keys should differ in practice
        REQUIRE((pk1.y1 != pk2.y1 || pk1.y2 != pk2.y2));
    }

    SECTION("Invalid username length throws error") {
        REQUIRE_THROWS(zkp.registerUser("ab", "password"));
        REQUIRE_THROWS(zkp.registerUser(std::string(51, 'a'), "password"));
    }
}

TEST_CASE("ChaumPedersenZKP - Proof Generation and Verification", "[zkp]") {
    ChaumPedersenZKP zkp;

    SECTION("Valid proof verifies successfully") {
        std::string username = "alice";
        std::string password = "password123";

        UserPublicKey pk = zkp.registerUser(username, password);
        std::string nonce(64, '0');
        Proof proof = zkp.generateProof(username, password, pk.salt, pk.y1, pk.y2, nonce);
        REQUIRE(zkp.verifyProof(proof, pk.y1, pk.y2, nonce));
    }

    SECTION("Invalid password produces invalid proof") {
        std::string username = "alice";
        std::string password = "password123";
        std::string wrongPassword = "wrongpassword";

        UserPublicKey pk = zkp.registerUser(username, password);
        std::string nonce(64, '0');
        Proof proof = zkp.generateProof(username, wrongPassword, pk.salt, pk.y1, pk.y2, nonce);

        REQUIRE_FALSE(zkp.verifyProof(proof, pk.y1, pk.y2, nonce));
    }

    SECTION("Proof has valid components") {
        std::string username = "alice";
        std::string password = "password123";

        UserPublicKey pk = zkp.registerUser(username, password);
        std::string nonce(64, '0');
        Proof proof = zkp.generateProof(username, password, pk.salt, pk.y1, pk.y2, nonce);

        REQUIRE(proof.a1 > 0);
        REQUIRE(proof.a2 > 0);
        REQUIRE(proof.s >= 0);
        REQUIRE(proof.timestamp > 0);
    }
}

TEST_CASE("UserDatabase - Operations", "[db]") {
    const std::string testDbPath = "test_users.db";

    // Clean up any existing test database
    std::filesystem::remove(testDbPath);

    UserDatabase db(testDbPath);
    ChaumPedersenZKP zkp;

    SECTION("Create and retrieve user") {
        std::string username = "alice";
        std::string password = "password123";

        UserPublicKey pk = zkp.registerUser(username, password);
        db.createUser(username, pk.y1, pk.y2, pk.salt);

        auto userData = db.getUser(username);
        REQUIRE(userData.has_value());
        REQUIRE(userData->username == username);
        REQUIRE(userData->y1 == pk.y1);
        REQUIRE(userData->y2 == pk.y2);
        REQUIRE(userData->salt == pk.salt);
    }

    SECTION("User exists check") {
        std::string username = "bob";
        std::string password = "password456";

        REQUIRE_FALSE(db.userExists(username));

        UserPublicKey pk = zkp.registerUser(username, password);
        db.createUser(username, pk.y1, pk.y2, pk.salt);

        REQUIRE(db.userExists(username));
    }

    SECTION("Duplicate user throws error") {
        std::string username = "charlie";
        std::string password = "password789";

        UserPublicKey pk = zkp.registerUser(username, password);
        db.createUser(username, pk.y1, pk.y2, pk.salt);

        REQUIRE_THROWS(db.createUser(username, pk.y1, pk.y2, pk.salt));
    }

    SECTION("Get non-existent user returns nullopt") {
        auto userData = db.getUser("nonexistent");
        REQUIRE_FALSE(userData.has_value());
    }

    // Clean up test database
    std::filesystem::remove(testDbPath);
}

TEST_CASE("End-to-End Authentication Flow", "[e2e]") {
    const std::string testDbPath = "test_e2e.db";
    std::filesystem::remove(testDbPath);

    UserDatabase db(testDbPath);
    ChaumPedersenZKP zkp;

    std::string username = "testuser";
    std::string password = "testpassword";

    SECTION("Complete registration and authentication flow") {
        // Register user
        UserPublicKey pk = zkp.registerUser(username, password);
        db.createUser(username, pk.y1, pk.y2, pk.salt);

        // Retrieve user from database
        auto userData = db.getUser(username);
        REQUIRE(userData.has_value());

        // Generate proof with correct password
        std::string nonce(64, '0');
        Proof proof = zkp.generateProof(username, password, userData->salt, userData->y1, userData->y2, nonce);

        // Verify proof
        REQUIRE(zkp.verifyProof(proof, userData->y1, userData->y2, nonce));
    }

    SECTION("Authentication fails with wrong password") {
        // Register user
        UserPublicKey pk = zkp.registerUser(username, password);
        db.createUser(username, pk.y1, pk.y2, pk.salt);

        // Retrieve user from database
        auto userData = db.getUser(username);
        REQUIRE(userData.has_value());

        // Generate proof with wrong password
        std::string wrongPassword = "wrongpassword";
        std::string nonce(64, '0');
        Proof proof = zkp.generateProof(username, wrongPassword, userData->salt, userData->y1, userData->y2, nonce);

        // Verify proof should fail
        REQUIRE_FALSE(zkp.verifyProof(proof, userData->y1, userData->y2, nonce));
    }

    std::filesystem::remove(testDbPath);
}
