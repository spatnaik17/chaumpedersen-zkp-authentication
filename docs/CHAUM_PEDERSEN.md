# Chaum-Pedersen Protocol

## Table of Contents
1. [Protocol Overview](#protocol-overview)
2. [Why Chaum-Pedersen?](#why-chaum-pedersen)
3. [Mathematical Setup](#mathematical-setup)
4. [Protocol Steps](#protocol-steps)
5. [Proof of Correctness](#proof-of-correctness)
6. [Security Analysis](#security-analysis)
7. [Implementation in Our System](#implementation-in-our-system)

## Protocol Overview

The Chaum-Pedersen protocol is a **zero-knowledge proof of equality of discrete logarithms**. It allows a prover to demonstrate that they know a secret x such that:

```
y₁ = g^x mod p  AND  y₂ = h^x mod p
```

where the same secret x is used for both exponentiations, without revealing x.

### Key Innovation

While Schnorr's protocol proves knowledge of a single discrete log, Chaum-Pedersen proves **equality** of discrete logs across different bases (g and h), which provides stronger security guarantees for authentication.

## Why Chaum-Pedersen?

### Advantages Over Simple Schnorr

1. **Dual Commitment**: Two independent bases provide redundancy
2. **Stronger Binding**: Harder to forge due to two simultaneous equations
3. **Flexibility**: Can extend to multiple bases (n-way)
4. **Cryptographic Diversity**: Failure in one group doesn't compromise entire system

### Comparison

| Aspect | Schnorr | Chaum-Pedersen |
|--------|---------|----------------|
| Bases | 1 (g) | 2+ (g, h) |
| Equations to satisfy | 1 | 2 |
| Security | Good | Better |
| Computational cost | Lower | Slightly higher |
| Flexibility | Limited | Extensible |

## Mathematical Setup

### System Parameters (Public)

```
p   : A large safe prime (2048 bits)
      Safe prime means p = 2q + 1 where q is also prime

q   : (p-1)/2, also prime

g   : A generator of the subgroup of order q in ℤₚ*

h   : Another independent generator (h ≠ g)
```

### User Credentials

```
Secret (Private):
  x : User's secret derived from password
      x ∈ {1, 2, ..., q-1}

Public Keys (Stored on Server):
  y₁ = g^x mod p
  y₂ = h^x mod p
  salt : Random salt used in password derivation
```

## Protocol Steps

### Phase 1: Registration

**Purpose**: Create public keys from password without revealing password to server

**Steps:**

```
Client Side:
1. User provides: username, password

2. Generate random salt (256 bits):
   salt ← Random()

3. Derive secret from password:
   x = Hash(username || password || salt) mod q

4. Compute public keys:
   y₁ = g^x mod p
   y₂ = h^x mod p

5. Send to server:
   (username, y₁, y₂, salt)

Server Side:
6. Store in database:
   DB[username] = (y₁, y₂, salt)

Note: Server never sees password or x!
```

**Mathematical Flow:**
```
Password
   ↓
x = H(username || password || salt) mod q
   ↓
y₁ = g^x mod p,  y₂ = h^x mod p
   ↓
Server stores (y₁, y₂, salt)
```

### Phase 2: Authentication (Interactive Version)

**Purpose**: Prove knowledge of x without revealing it

```
Client (Prover)              Server (Verifier)
----------------              -----------------
Has: x, password             Has: y₁, y₂, salt

1. Generate random k ∈ {1,...,q-1}

2. Compute commitments:
   a₁ = g^k mod p
   a₂ = h^k mod p

3. Send (a₁, a₂) --------->
                            4. Generate random challenge:
                               c ∈ {0, 1, ..., 2^256}

                 <--------- 5. Send c

6. Compute response:
   s = k - c·x mod q

7. Send s ----------------->
                            8. Verify:
                               Check: g^s · y₁^c ≟ a₁ mod p
                               Check: h^s · y₂^c ≟ a₂ mod p

                            9. Accept if both equations hold
```

### Phase 2b: Authentication (Non-Interactive - Fiat-Shamir)

**Purpose**: Same as interactive, but without server generating challenge

```
Client (Prover)              Server (Verifier)
----------------              -----------------

1. Generate random k ∈ {1,...,q-1}

2. Compute commitments:
   a₁ = g^k mod p
   a₂ = h^k mod p

3. Obtain server-provided one-time nonce and derive challenge:
   c = Hash(a₁ || a₂ || y₁ || y₂ || nonce) mod q

4. Compute response:
   s = k - c·x mod q

5. Send (a₁, a₂, s, nonce) ---->
                            7. Retrieve from DB:
                               (y₁, y₂, salt)

8. Check nonce validity and single-use

9. Recompute challenge:
   c' = Hash(a₁||a₂||y₁||y₂||nonce) mod q

                            10. Verify:
                                g^s · y₁^c' ≟ a₁ mod p
                                h^s · y₂^c' ≟ a₂ mod p

                            11. Accept if both hold
```

**Our Implementation Uses**: Non-Interactive (Fiat-Shamir)

## Proof of Correctness

### Why Verification Works

**Equation 1: g^s · y₁^c ≡ a₁ (mod p)**

```
Proof:
  g^s · y₁^c
= g^s · (g^x)^c                    [substitute y₁ = g^x]
= g^s · g^(xc)                      [exponent rule]
= g^(s + xc)                        [exponent rule]
= g^((k - cx) + xc)                 [substitute s = k - cx]
= g^(k - cx + xc)                   [expand]
= g^k                               [simplify]
= a₁  ✓                             [by definition]
```

**Equation 2: h^s · y₂^c ≡ a₂ (mod p)**

```
Proof:
  h^s · y₂^c
= h^s · (h^x)^c                    [substitute y₂ = h^x]
= h^s · h^(xc)                      [exponent rule]
= h^(s + xc)                        [exponent rule]
= h^((k - cx) + xc)                 [substitute s = k - cx]
= h^k                               [simplify]
= a₂  ✓                             [by definition]
```

### Completeness

**Theorem**: If prover knows x, verifier always accepts.

**Proof**:
Given that prover knows x and follows protocol:
1. Computes a₁ = g^k, a₂ = h^k correctly
2. Computes s = k - cx correctly
3. Both verification equations hold (proven above)
4. Therefore: P(Accept | Honest Prover) = 1 ✓

### Soundness

**Theorem**: If prover doesn't know x, probability of acceptance is negligible.

**Proof Sketch**:
1. To satisfy g^s · y₁^c = a₁, need s such that g^s = a₁ · y₁^(-c)
2. To satisfy h^s · y₂^c = a₂, need s such that h^s = a₂ · y₂^(-c)
3. If y₁ = g^x and y₂ = h^x for different x values, these equations conflict
4. Probability of guessing valid (a₁, a₂, s) without knowing x is ≤ 1/q
5. With q ≈ 2^2047, this is negligible ✓

### Zero-Knowledge Property

**Theorem**: Verifier learns nothing about x except that prover knows it.

**Proof** (Simulator Argument):
1. **Simulator** (without knowing x):
   - Choose random s, c
   - Compute a₁ = g^s · y₁^c
   - Compute a₂ = h^s · y₂^c
   - Output (a₁, a₂, c, s)

2. This transcript is indistinguishable from real protocol:
   - In real protocol: (a₁, a₂) random, then c determined, then s computed
   - In simulation: c, s random, then (a₁, a₂) computed
   - Both result in uniformly random (a₁, a₂, c, s) satisfying equations

3. Since simulator produces identical distribution without knowing x:
   - Real transcript reveals nothing beyond validity ✓

## Security Analysis

### Threat Model

**Attacker Capabilities:**
1. Can observe all public values: p, g, h, y₁, y₂
2. Can observe proofs: (a₁, a₂, s, t)
3. Can attempt to forge proofs
4. Cannot solve discrete logarithm in polynomial time

**Security Goals:**
1. Attacker cannot learn x (password)
2. Attacker cannot forge valid proof without x
3. Attacker cannot replay old proofs

### Attack Scenarios

#### 1. Brute Force Attack on x

**Attack**: Try all possible values of x

**Defense**:
- x is derived from Hash(password || username || salt)
- Password space: ~2^40 for strong passwords
- Even if password is weak, salt adds 256 bits of entropy
- Total search space: 2^256 (infeasible)

**Outcome**: ❌ Infeasible

#### 2. Discrete Logarithm Attack

**Attack**: Compute x from y₁ = g^x mod p

**Defense**:
- Best known algorithm: Number Field Sieve
- Complexity: exp(O(∛(log p)))
- For 2048-bit p: ~2^112 operations
- Currently infeasible even with supercomputers

**Outcome**: ❌ Infeasible (with current technology)

#### 3. Replay Attack

**Attack**: Record valid proof and replay it later

**Defense**:
- Server issues a one-time `nonce` per attempt
- Challenge binds to `nonce`: c = H(a₁||a₂||y₁||y₂||nonce)
- Nonces are single-use and short-lived; replays are rejected

**Outcome**: ❌ Prevented by one-time, short-lived nonces

#### 4. Man-in-the-Middle Attack

**Attack**: Intercept and modify proof

**Defense**:
- Challenge binds to commitments: c = Hash(a₁ || a₂ || y₁ || y₂)
- Any modification invalidates verification
- Attacker cannot recompute valid s without x
- HTTPS provides additional transport security

**Outcome**: ❌ Prevented by cryptographic binding

#### 5. Parallel Attack (Multiple Provers)

**Attack**: Many attackers try simultaneously

**Defense**:
- Each guess has probability 1/q of success
- Even with 2^40 parallel attackers
- Probability of any success: 2^40 / 2^2047 ≈ 2^-2007
- Still negligible

**Outcome**: ❌ Still infeasible

### Security Parameters

| Parameter | Value | Security |
|-----------|-------|----------|
| Prime size (p) | 2048 bits | ~112-bit security |
| Subgroup size (q) | 2047 bits | ~111-bit security |
| Challenge size (c) | 256 bits | 128-bit security |
| Salt size | 256 bits | 128-bit security |
| Nonce lifetime | ~5 minutes | Replay prevention |

## Implementation in Our System

### Key Implementation Decisions

#### 1. Safe Prime Generation
```python
# Generate q (prime)
q = generate_prime(2047 bits)

# Compute p = 2q + 1
p = 2 * q + 1

# Verify p is also prime
if is_prime(p):
    # p is a safe prime
```

**Why Safe Primes?**
- Ensures large subgroup (size q)
- Prevents small subgroup attacks
- Standard for discrete log cryptography

#### 2. Generator Selection
```python
def find_generator(p, q):
    while True:
        candidate = random(2, p-1)
        # Check candidate^2 ≠ 1 and candidate^q ≠ 1
        if pow(candidate, 2, p) != 1 and pow(candidate, q, p) != 1:
            return candidate
```

**Why This Check?**
- Ensures generator has large order
- Avoids trivial subgroups
- Maximizes security

#### 3. Password Derivation
```python
def derive_x(username, password, salt):
    combined = username + password + salt
    hash_value = SHA256(combined)
    x = int(hash_value) mod q
    if x == 0:
        x = 1  # Ensure x ≠ 0
    return x
```

**Why Include Username and Salt?**
- Salt prevents rainbow table attacks
- Username prevents cross-user attacks
- Both add domain separation

#### 4. Challenge Computation
```python
def compute_challenge(a1, a2, y1, y2, nonce_hex):
    combined = f"{a1:x}|{a2:x}|{y1:x}|{y2:x}|{nonce_hex.lower()}"
    hash_value = SHA256(combined)
    c = int(hash_value) mod q
    return c
```

**Why Hash All Values?**
- Binds challenge to commitments
- Prevents malleability attacks
- Fiat-Shamir transform

#### 5. Nonce Validation
Server validates that the nonce is bound to the username, unused, and unexpired. Reused or expired nonces are rejected.

### Code Flow

```
Registration:
  password → derive_x() → x → (y₁ = g^x, y₂ = h^x) → Database

Authentication:
  password → derive_x() → x → generate_proof()
    ↓
  random k → (a₁ = g^k, a₂ = h^k)
    ↓
  c = Hash(a₁, a₂, y₁, y₂, nonce)
    ↓
  s = k - c·x
    ↓
  Proof(a₁, a₂, s, nonce) → Server
    ↓
  verify_proof(): Check equations → Accept/Reject
```

## Practical Considerations

### Performance Optimization

1. **Parameter Caching**: Generate (p, q, g, h) once at startup
2. **Modular Exponentiation**: Use fast algorithms (square-and-multiply)
3. **Precomputation**: Can precompute g^x once per session

### Error Handling

```python
# Handle edge cases
if x == 0:
    x = 1  # Never use zero as secret

if k == 0:
    k = random(1, q-1)  # Regenerate if zero

# Nonce validation happens server-side:
# - reject if nonce is missing, reused or expired
```

### Database Schema

```sql
CREATE TABLE users (
    username TEXT PRIMARY KEY,
    y1 TEXT NOT NULL,        -- Stored as hex string
    y2 TEXT NOT NULL,        -- Stored as hex string
    salt TEXT NOT NULL       -- 256-bit hex string
);
```

## Comparison with Other Protocols

| Protocol | Bases | Equations | Use Case |
|----------|-------|-----------|----------|
| **Schnorr** | 1 | 1 | Digital signatures |
| **Chaum-Pedersen** | 2+ | 2+ | Authentication, equality proofs |
| **Okamoto** | 2 | 1 | Commitment schemes |
| **Guillou-Quisquater** | 1 | 1 | RSA-based ZKP |

## Extensions and Variants

### 1. Multiple Bases (n-Chaum-Pedersen)
```
Prove: y₁ = g₁^x, y₂ = g₂^x, ..., yₙ = gₙ^x
Verification: n equations instead of 2
```

### 2. Threshold Chaum-Pedersen
```
Prove: Know t out of n secrets
Useful for multi-party protocols
```

### 3. Range Proof Extension
```
Prove: x ∈ [a, b] while still proving y = g^x
Applications: Anonymous credentials
```

## Summary

The Chaum-Pedersen protocol provides:

✅ **Zero-Knowledge**: Server learns nothing about password
✅ **Strong Security**: 112-bit security level
✅ **Efficient**: Fast verification (~0.1s)
✅ **Non-Interactive**: No back-and-forth needed
✅ **Replay Protection**: One-time, short-lived nonces
✅ **Proven Secure**: Based on hardness of discrete log

This makes it ideal for password-less authentication systems.

## References

1. **Chaum, D., & Pedersen, T. P. (1992)**. "Wallet databases with observers." In CRYPTO.
2. **Schnorr, C. P. (1991)**. "Efficient signature generation by smart cards." Journal of Cryptology.
3. **Fiat, A., & Shamir, A. (1986)**. "How to prove yourself." In CRYPTO.
4. **Bellare, M., & Rogaway, P. (1993)**. "Random oracles are practical." ACM CCS.

## Next Steps

- See [IMPLEMENTATION.md](IMPLEMENTATION.md) for detailed code walkthrough
- See [MATH_DETAILS.md](MATH_DETAILS.md) for step-by-step examples
- Try the [interactive demo](../examples/) to see it in action
