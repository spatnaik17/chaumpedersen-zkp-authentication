# Documentation Index

Complete guide to the Zero-Knowledge Proof Authentication System.

## Quick Navigation

### 🚀 Getting Started
1. **[QUICKSTART.md](../QUICKSTART.md)** - Get up and running in 5 minutes
2. **[README.md](../README.md)** - Project overview and main documentation

### 📚 Learn the Theory

**For Beginners - Start Here:**

0. **[VISUAL_GUIDE.md](VISUAL_GUIDE.md)** - Visual introduction (START HERE!)
   - Diagrams and analogies
   - Ali Baba's cave analogy
   - Registration and authentication flows
   - Traditional vs ZKP comparison
   - **Time to read: 15-20 minutes**

**Recommended Reading Order:**

1. **[ZKP_THEORY.md](ZKP_THEORY.md)** - Dive deeper
   - What are Zero-Knowledge Proofs?
   - Properties: Completeness, Soundness, Zero-Knowledge
   - Interactive vs Non-Interactive proofs
   - Why ZKP for authentication?
   - **Time to read: 20-30 minutes**

2. **[CHAUM_PEDERSEN.md](CHAUM_PEDERSEN.md)** - The protocol
   - Protocol overview
   - Why Chaum-Pedersen over Schnorr?
   - Mathematical setup (parameters, keys)
   - Step-by-step protocol execution
   - Security analysis
   - **Time to read: 30-40 minutes**

3. **[IMPLEMENTATION.md](IMPLEMENTATION.md)** - How it's coded
   - Complete authentication flow diagram
   - Step-by-step mathematical example with real numbers
   - Code walkthrough (Python and C++)
   - Verification process explained
   - Security properties in practice
   - **Time to read: 40-50 minutes**

### 💻 Implementation Guides

**Choose Your Language:**

- **[cpp/README.md](../cpp/README.md)** - C++ Implementation
  - Build instructions
  - Dependencies
  - Performance benchmarks
  - Deployment guide
  - Best for: High Performance

- **[python/README.md](../python/README.md)** - Python Implementation
  - Installation
  - Quick start
  - Testing
  - Development tips
  - Best for: Learning, prototyping, research

- **[IMPLEMENTATION_COMPARISON.md](../IMPLEMENTATION_COMPARISON.md)**
  - Side-by-side feature comparison
  - Performance benchmarks
  - Use case recommendations
  - Migration guide

### 🔌 API Reference

**[API.md](API.md)** - REST API Documentation
- Endpoint specifications
- Request/response formats
- Error codes
- Security considerations
- Example requests with curl

## Documentation Structure

```
docs/
├── INDEX.md                  # This file - navigation hub
├── ZKP_THEORY.md            # Theory and foundations
├── CHAUM_PEDERSEN.md        # Protocol specification
├── IMPLEMENTATION.md         # Mathematical implementation
└── API.md                   # API reference

Root files:
├── README.md                 # Main project documentation
├── QUICKSTART.md            # Quick start guide
└── IMPLEMENTATION_COMPARISON.md  # C++ vs Python

Implementation docs:
├── cpp/README.md            # C++ guide
└── python/README.md         # Python guide
```

## Learning Paths

### Path 1: I Want to Use It (Practical)
1. [QUICKSTART.md](../QUICKSTART.md) - Get it running
2. [API.md](API.md) - Use the API
3. [README.md](../README.md) - Understand what's possible

### Path 2: I Want to Understand It (Theory)
1. [ZKP_THEORY.md](ZKP_THEORY.md) - Learn ZKP basics
2. [CHAUM_PEDERSEN.md](CHAUM_PEDERSEN.md) - Study the protocol
3. [IMPLEMENTATION.md](IMPLEMENTATION.md) - See it in action

### Path 3: I Want to Modify It (Development)
1. [IMPLEMENTATION_COMPARISON.md](../IMPLEMENTATION_COMPARISON.md) - Choose implementation
2. [cpp/README.md](../cpp/README.md) or [python/README.md](../python/README.md)
3. [IMPLEMENTATION.md](IMPLEMENTATION.md) - Understand the code
4. [API.md](API.md) - Maintain API compatibility

### Path 4: I Want to Deploy It
1. [cpp/README.md](../cpp/README.md) - Build C++ version
2. [CHAUM_PEDERSEN.md](CHAUM_PEDERSEN.md) - Security analysis
3. [API.md](API.md) - API documentation
4. [README.md](../README.md) - Security features

## Key Concepts

### Zero-Knowledge Proof
**The core idea**: Prove you know a secret without revealing the secret.

**In our system**: Prove you know your password without sending the password to the server.

**Read more**: [ZKP_THEORY.md](ZKP_THEORY.md)

### Chaum-Pedersen Protocol
**What it does**: Proves equality of discrete logarithms across different bases.

**Why it matters**: Provides stronger security than single-base protocols like Schnorr.

**The math**:
```
Prove: y₁ = g^x AND y₂ = h^x (same x for both)
Without revealing: x
```

**Read more**: [CHAUM_PEDERSEN.md](CHAUM_PEDERSEN.md)

### Fiat-Shamir Transform
**What it does**: Makes interactive proofs non-interactive.

**How**: Replace random challenge with hash-based challenge.

**Benefit**: One-shot proof, no back-and-forth needed.

**Read more**: [ZKP_THEORY.md#fiat-shamir-transform](ZKP_THEORY.md)

### Discrete Logarithm Problem
**The hard problem**: Given y = g^x mod p, find x.

**Why it's hard**: Best known algorithms take exponential time.

**Our security**: Based on 2048-bit discrete log (~112-bit security).

**Read more**: [ZKP_THEORY.md#discrete-logarithm-problem](ZKP_THEORY.md)

## Frequently Asked Questions

### General Questions

**Q: Is this production-ready?**
A: This is a proof-of-concept for research and education. For practical usage:
- Add rate limiting
- Implement HTTPS/TLS
- Add comprehensive logging
- Consider using pre-generated parameters
- Perform security audit

**Q: How does it compare to password authentication?**
A: See comparison table in [ZKP_THEORY.md#why-zkp-for-authentication](ZKP_THEORY.md#why-zkp-for-authentication)

**Q: Can I use both C++ and Python together?**
A: Yes! They share the same database format and API. You can even run both servers with different databases.

### Technical Questions

**Q: What's the security level?**
A: ~112-bit security (2048-bit primes). See [CHAUM_PEDERSEN.md#security-parameters](CHAUM_PEDERSEN.md)

**Q: How fast is it?**
A:
- C++: ~500 req/sec, 0.1s per auth
- Python: ~200 req/sec, 0.5s per auth

See [IMPLEMENTATION_COMPARISON.md](../IMPLEMENTATION_COMPARISON.md)

**Q: Is it quantum-resistant?**
A: No. Current implementation uses discrete log which is vulnerable to Shor's algorithm. For post-quantum security, consider lattice-based or hash-based ZKP schemes.

**Q: How do I prevent replay attacks?**
A: Already implemented! We use one-time, short-lived nonces bound into the challenge. See [CHAUM_PEDERSEN.md#replay-attack-prevention](CHAUM_PEDERSEN.md)

### Implementation Questions

**Q: Which implementation should I use?**
A:
- **Python** for: Learning, prototyping, quick deployment
- **C++** for: High Performance, Embedded Systems

See detailed comparison in [IMPLEMENTATION_COMPARISON.md](../IMPLEMENTATION_COMPARISON.md)

**Q: Can I extend to multiple bases (more than g and h)?**
A: Yes! See [CHAUM_PEDERSEN.md#extensions-and-variants](CHAUM_PEDERSEN.md)

**Q: How do I customize the security parameters?**
A: Modify the prime size in parameter generation. See [IMPLEMENTATION.md#code-walkthrough](IMPLEMENTATION.md)

## Mathematical Notation Guide

Throughout the documentation, we use standard cryptographic notation:

| Symbol | Meaning |
|--------|---------|
| `p` | Large prime modulus (2048 bits) |
| `q` | (p-1)/2, also prime (safe prime) |
| `g, h` | Generators of subgroup |
| `x` | Secret (derived from password) |
| `y₁, y₂` | Public keys (y₁ = g^x, y₂ = h^x) |
| `k` | Random ephemeral value |
| `a₁, a₂` | Commitments (a₁ = g^k, a₂ = h^k) |
| `c` | Challenge (hash-based) |
| `s` | Response (s = k - c·x) |
| `mod p` | Modulo p (remainder after division by p) |
| `≡` | Congruent modulo p |
| `≟` | Check if equal |
| `∈` | Element of (membership) |
| `ℤₚ*` | Integers modulo p (multiplicative group) |

## Code Examples

### Basic Usage (Python)

```python
from zkp import ChaumPedersenZKP
from db import UserDatabase

# Initialize
zkp = ChaumPedersenZKP()
db = UserDatabase("users.db")

# Register
pk = zkp.register_user("alice", "password123")
db.create_user("alice", pk.y1, pk.y2, pk.salt)

# Authenticate
user = db.get_user("alice")
proof = zkp.generate_proof("alice", "password123",
                           user.salt, user.y1, user.y2)

# Verify
if zkp.verify_proof(proof, user.y1, user.y2):
    print("✓ Authenticated!")
else:
    print("✗ Authentication failed")
```

### Basic Usage (C++)

```cpp
#include "zkp/chaum_pedersen.hpp"
#include "db/user_database.hpp"

// Initialize
zkp::ChaumPedersenZKP zkp;
db::UserDatabase db("users.db");

// Register
auto pk = zkp.registerUser("alice", "password123");
db.createUser("alice", pk.y1, pk.y2, pk.salt);

// Authenticate
auto user = db.getUser("alice");
auto proof = zkp.generateProof("alice", "password123",
                               user->salt, user->y1, user->y2);

// Verify
if (zkp.verifyProof(proof, user->y1, user->y2)) {
    std::cout << "✓ Authenticated!" << std::endl;
} else {
    std::cout << "✗ Authentication failed" << std::endl;
}
```

## Contributing

When contributing, please:
1. Read relevant documentation first
2. Follow existing code style
3. Add tests for new features
4. Update documentation
5. Ensure both C++ and Python implementations stay in sync (if applicable)

## Getting Help

1. Check [QUICKSTART.md](../QUICKSTART.md) for common setup issues
2. Read relevant theory docs for conceptual questions
3. Review [API.md](API.md) for API-related questions
4. Check [IMPLEMENTATION.md](IMPLEMENTATION.md) for code questions

## Document Versions

All documentation is synchronized with the codebase version.

**Last Updated**: 2025-10-05
**Code Version**: 1.0.0

---

Happy learning! Start with [QUICKSTART.md](../QUICKSTART.md) or dive into [ZKP_THEORY.md](ZKP_THEORY.md).
