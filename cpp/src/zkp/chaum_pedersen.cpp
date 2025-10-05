#include "chaum_pedersen.hpp"
#include <cryptopp/sha.h>
#include <cryptopp/hex.h>
#include <cryptopp/filters.h>
#include <cryptopp/nbtheory.h>
#include <stdexcept>
#include <sstream>
#include <chrono>
#include <iomanip>

using namespace CryptoPP;

namespace zkp {

ChaumPedersenZKP::ChaumPedersenZKP() {
    generateParameters(2048);
}

ChaumPedersenZKP::ChaumPedersenZKP(int bits, bool predefined) {
    if (predefined) {
        setPredefinedParameters(bits);
    } else {
        generateParameters(bits);
    }
}

void ChaumPedersenZKP::generateParameters(int bits) {
    // Generate safe prime p = 2q + 1 for given bits

    do {
        q_ = Integer(rng_, bits - 1, bits - 1);
        MakeRandomWithKeySize(rng_, q_, bits - 1);
        q_.Randomize(rng_, Integer::One(), Integer::Power2(bits - 1));

        if (!IsPrime(q_, 25)) {
            continue;
        }

        p_ = 2 * q_ + 1;

        if (IsPrime(p_, 25)) {
            break;
        }
    } while (true);

    // Find generators g and h
    Integer candidate;
    do {
        candidate = Integer(rng_, Integer::Two(), p_ - 1);
        if (isGenerator(candidate, p_, q_)) {
            g_ = candidate;
            break;
        }
    } while (true);

    do {
        candidate = Integer(rng_, Integer::Two(), p_ - 1);
        if (isGenerator(candidate, p_, q_) && candidate != g_) {
            h_ = candidate;
            break;
        }
    } while (true);
}

void ChaumPedersenZKP::setPredefinedParameters(int bits) {
    #include "predefined_params.hpp"
    std::string p_hex;
    if (bits == 2048) {
        p_hex = predef::P_2048;
    } else if (bits == 4096) {
        // Placeholder prime not fully embedded
        throw std::runtime_error("4096-bit predefined parameters not embedded; use generate mode");
    } else {
        throw std::runtime_error("Unsupported bits; choose 2048 or 4096");
    }
    // Parse hex to Integer
    std::istringstream(p_hex) >> std::hex >> p_;
    q_ = (p_ - 1) / 2;
    // Base generator for MODP groups is 2; derive subgroup generator of order q: g = 2^2 mod p
    Integer gbase = Integer::Two();
    g_ = a_exp_b_mod_c(gbase, Integer::Two(), p_);
    // Derive second generator h = g^r mod p
    Integer r(rng_, Integer::One(), q_ - 1);
    h_ = a_exp_b_mod_c(g_, r, p_);
}

void ChaumPedersenZKP::setParameters(const std::string& p_hex, const std::string& q_hex,
                                     const std::string& g_hex, const std::string& h_hex) {
    std::istringstream(p_hex) >> std::hex >> p_;
    std::istringstream(q_hex) >> std::hex >> q_;
    std::istringstream(g_hex) >> std::hex >> g_;
    std::istringstream(h_hex) >> std::hex >> h_;
}

bool ChaumPedersenZKP::isGenerator(const Integer& candidate, const Integer& p, const Integer& q) {
    if (candidate <= 1 || candidate >= p) {
        return false;
    }

    // Check candidate^2 mod p != 1 and candidate^q mod p != 1
    Integer exp2 = a_exp_b_mod_c(candidate, Integer::Two(), p);
    Integer expQ = a_exp_b_mod_c(candidate, q, p);

    return (exp2 != 1) && (expQ != 1);
}

std::string ChaumPedersenZKP::generateSalt() {
    byte salt[32];
    rng_.GenerateBlock(salt, sizeof(salt));

    std::string encoded;
    HexEncoder encoder(new StringSink(encoded));
    encoder.Put(salt, sizeof(salt));
    encoder.MessageEnd();

    return encoded;
}

Integer ChaumPedersenZKP::deriveX(const std::string& username, const std::string& password,
                                   const std::string& salt) {
    SHA256 hash;
    byte digest[SHA256::DIGESTSIZE];

    std::string combined = username + password + salt;
    hash.CalculateDigest(digest, (const byte*)combined.data(), combined.size());

    Integer x(digest, SHA256::DIGESTSIZE);
    x = x % q_;

    if (x == 0) {
        x = Integer::One();
    }

    return x;
}

UserPublicKey ChaumPedersenZKP::registerUser(const std::string& username, const std::string& password) {
    if (username.length() < 3 || username.length() > 50) {
        throw std::runtime_error("Username must be 3-50 characters");
    }

    std::string salt = generateSalt();
    Integer x = deriveX(username, password, salt);

    Integer y1 = a_exp_b_mod_c(g_, x, p_);
    Integer y2 = a_exp_b_mod_c(h_, x, p_);

    UserPublicKey pk;
    pk.y1 = y1;
    pk.y2 = y2;
    pk.salt = salt;

    return pk;
}

Integer ChaumPedersenZKP::computeChallenge(const Integer& a1, const Integer& a2,
                                           const Integer& y1, const Integer& y2,
                                           const std::string& nonce_hex) {
    SHA256 hash;
    byte digest[SHA256::DIGESTSIZE];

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
        // Trim leading zeros in hex (keep at least one digit if needed)
        size_t pos = out.find_first_not_of('0');
        if (pos == std::string::npos) return std::string("0");
        return out.substr(pos);
    };

    std::string a1_hex = toHex(a1);
    std::string a2_hex = toHex(a2);
    std::string y1_hex = toHex(y1);
    std::string y2_hex = toHex(y2);
    std::string combined = a1_hex + "|" + a2_hex + "|" + y1_hex + "|" + y2_hex + "|";
    // nonce already expected as lowercase hex
    combined += nonce_hex;

    hash.CalculateDigest(digest, (const byte*)combined.data(), combined.size());

    Integer c(digest, SHA256::DIGESTSIZE);
    c = c % q_;

    return c;
}

Proof ChaumPedersenZKP::generateProof(const std::string& username, const std::string& password,
                                      const std::string& salt, const Integer& y1, const Integer& y2,
                                      const std::string& nonce_hex) {
    Integer x = deriveX(username, password, salt);

    // Generate random k
    Integer k(rng_, Integer::One(), q_ - 1);

    // Compute commitments a1 = g^k mod p, a2 = h^k mod p
    Integer a1 = a_exp_b_mod_c(g_, k, p_);
    Integer a2 = a_exp_b_mod_c(h_, k, p_);

    // Compute Fiat-Shamir challenge (binds to nonce)
    Integer c = computeChallenge(a1, a2, y1, y2, nonce_hex);

    // Compute response s = k - c*x mod q
    Integer s = (k - c * x) % q_;
    if (s < 0) {
        s += q_;
    }

    // Get current timestamp
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();

    Proof proof;
    proof.a1 = a1;
    proof.a2 = a2;
    proof.s = s;
    proof.timestamp = static_cast<uint64_t>(timestamp);

    return proof;
}

bool ChaumPedersenZKP::verifyProof(const Proof& proof, const Integer& y1, const Integer& y2,
                                   const std::string& nonce_hex) {
    // Recompute challenge (nonce-bound)
    Integer c = computeChallenge(proof.a1, proof.a2, y1, y2, nonce_hex);

    // Verify: g^s * y1^c = a1 mod p
    Integer left1 = (a_exp_b_mod_c(g_, proof.s, p_) * a_exp_b_mod_c(y1, c, p_)) % p_;
    if (left1 != proof.a1) {
        return false;
    }

    // Verify: h^s * y2^c = a2 mod p
    Integer left2 = (a_exp_b_mod_c(h_, proof.s, p_) * a_exp_b_mod_c(y2, c, p_)) % p_;
    if (left2 != proof.a2) {
        return false;
    }

    return true;
}

} // namespace zkp
