#include <catch2/catch.hpp>
#include "../src/zkp/chaum_pedersen.hpp"

using namespace zkp;

static void set_small_params(ChaumPedersenZKP& zkp) {
    // p=23, q=11, g=5, h=10
    zkp.setParameters("17", "b", "5", "a");
}

TEST_CASE("ZKP verify with correct and wrong nonce", "[zkp]") {
    ChaumPedersenZKP zkp;
    set_small_params(zkp);

    auto pk = zkp.registerUser("alice", "password");
    std::string nonce(64, 'a');

    auto proof = zkp.generateProof("alice", "password", pk.salt, pk.y1, pk.y2, nonce);
    REQUIRE(zkp.verifyProof(proof, pk.y1, pk.y2, nonce));

    std::string bad_nonce(64, 'b');
    REQUIRE_FALSE(zkp.verifyProof(proof, pk.y1, pk.y2, bad_nonce));
}

TEST_CASE("ZKP fails with wrong public keys", "[zkp]") {
    ChaumPedersenZKP zkp;
    set_small_params(zkp);

    auto pk1 = zkp.registerUser("alice", "password");
    auto pk2 = zkp.registerUser("bob", "password");
    std::string nonce(64, 'c');

    auto proof = zkp.generateProof("alice", "password", pk1.salt, pk1.y1, pk1.y2, nonce);
    REQUIRE_FALSE(zkp.verifyProof(proof, pk2.y1, pk2.y2, nonce));
}

