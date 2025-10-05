#ifndef CHAUM_PEDERSEN_HPP
#define CHAUM_PEDERSEN_HPP

#include <cryptopp/integer.h>
#include <cryptopp/osrng.h>
#include <string>
#include <cstdint>

using CryptoPP::Integer;
using CryptoPP::AutoSeededRandomPool;

namespace zkp {

struct UserPublicKey {
    Integer y1;
    Integer y2;
    std::string salt;
};

struct Proof {
    Integer a1;
    Integer a2;
    Integer s;
    uint64_t timestamp;
};

class ChaumPedersenZKP {
public:
    ChaumPedersenZKP();
    ChaumPedersenZKP(int bits, bool predefined);

    void generateParameters(int bits = 2048);
    void setPredefinedParameters(int bits);
    void setParameters(const std::string& p_hex, const std::string& q_hex,
                       const std::string& g_hex, const std::string& h_hex);

    UserPublicKey registerUser(const std::string& username, const std::string& password);

    Proof generateProof(const std::string& username, const std::string& password,
                       const std::string& salt, const Integer& y1, const Integer& y2,
                       const std::string& nonce_hex);

    bool verifyProof(const Proof& proof, const Integer& y1, const Integer& y2,
                     const std::string& nonce_hex);

    const Integer& getP() const { return p_; }
    const Integer& getG() const { return g_; }
    const Integer& getH() const { return h_; }

private:
    Integer p_;  // Prime modulus (2048-bit safe prime)
    Integer q_;  // (p-1)/2
    Integer g_;  // Generator
    Integer h_;  // Second generator
    AutoSeededRandomPool rng_;

    Integer deriveX(const std::string& username, const std::string& password,
                   const std::string& salt);
    Integer computeChallenge(const Integer& a1, const Integer& a2,
                            const Integer& y1, const Integer& y2,
                            const std::string& nonce_hex);
    std::string generateSalt();
    bool isGenerator(const Integer& candidate, const Integer& p, const Integer& q);
};

} // namespace zkp

#endif // CHAUM_PEDERSEN_HPP
