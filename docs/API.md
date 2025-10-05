# ZKP Authentication API Documentation

## Base URL
```
http://localhost:8080
```

## Authentication

All endpoints use JSON for request and response bodies. The `/verify` endpoint requires a session token in the `Authorization` header.

All large integers (y1, y2, a1, a2, s, p, q, g, h) are serialized as lowercase hexadecimal strings without prefixes.

---

## Endpoints

### 1. Get Parameters

Return the group parameters used for cryptographic operations.

**Endpoint:** `GET /params`

**Success Response:**

**Code:** `200 OK`

**Content:**
```json
{
  "p": "hex",
  "q": "hex",
  "g": "hex",
  "h": "hex",
  "bits": 2048,
  "mode": "predefined"
}
```

---

### 2. Register User

Client-side registration: the client computes `y1`, `y2`, and `salt` locally and submits them.

**Endpoint:** `POST /register`

**Request Headers:**
```
Content-Type: application/json
```

**Request Body:**
```json
{
  "username": "string",
  "y1": "hex",
  "y2": "hex",
  "salt": "hex"
}
```

**Parameters:**
- `username` (string, required): Username (3-50 alphanumeric characters)
- `y1`, `y2` (hex, required): Public keys computed from password-derived secret
- `salt` (hex, required): 256-bit random salt

**Success Response:**

**Code:** `200 OK`

**Content:**
```json
{
  "message": "User registered successfully",
  "username": "alice"
}
```

**Error Responses:**

**Code:** `400 Bad Request`

**Content:**
```json
{
  "error": "Missing username, y1, y2, or salt"
}
```
or
```json
{
  "error": "Username must be 3-50 characters"
}
```

**Code:** `409 Conflict`

**Content:**
```json
{
  "error": "User already exists"
}
```

**Example:**
```bash
curl -X POST http://localhost:8080/register \
  -H "Content-Type: application/json" \
  -d '{"username": "alice", "y1": "<hex>", "y2": "<hex>", "salt": "<hex>"}'
```

---

### 3. Request Challenge

Obtain a one-time `nonce` and the user’s public data to build a proof locally.

**Endpoint:** `POST /challenge`

**Request Headers:**
```
Content-Type: application/json
```

**Request Body:**
```json
{
  "username": "string"
}
```

**Success Response:**

**Code:** `200 OK`

**Content:**
```json
{
  "username": "alice",
  "y1": "hex",
  "y2": "hex",
  "salt": "hex",
  "nonce": "hex",
  "expires_at": 1730812345
}
```

---

### 4. Authenticate User

Submit a zero-knowledge proof for verification to obtain a session token.

**Endpoint:** `POST /authenticate`

**Request Headers:**
```
Content-Type: application/json
```

**Request Body:**
```json
{
  "username": "string",
  "a1": "hex",
  "a2": "hex",
  "s": "hex",
  "nonce": "hex"
}
```

**Parameters:**
- `username` (string, required): Registered username
- `a1`, `a2`, `s` (hex, required): Proof values computed client-side
- `nonce` (hex, required): Nonce from `/challenge`, single-use and time-limited

**Success Response:**

**Code:** `200 OK`

**Content:**
```json
{
  "message": "Authentication successful",
  "token": "a1b2c3d4e5f6789...",
  "username": "alice"
}
```

**Error Responses:**

**Code:** `400 Bad Request`

**Content:**
```json
{
  "error": "Missing username, a1, a2, s, or nonce"
}
```

**Code:** `401 Unauthorized`

**Content:**
```json
{
  "error": "Invalid credentials"
}
```
or
```json
{
  "error": "Authentication failed"
}
```

**Example:**
```bash
curl -X POST http://localhost:8080/authenticate \
  -H "Content-Type: application/json" \
  -d '{"username": "alice", "a1": "<hex>", "a2": "<hex>", "s": "<hex>", "nonce": "<hex>"}'
```

---

### 5. Verify Session

Verify if a session token is valid.

**Endpoint:** `GET /verify`

**Request Headers:**
```
Authorization: Bearer <token>
```

**Parameters:**
- `Authorization` header (string, required): Session token with "Bearer " prefix

**Success Response:**

**Code:** `200 OK`

**Content:**
```json
{
  "valid": true,
  "message": "Session is valid"
}
```

**Error Responses:**

**Code:** `401 Unauthorized`

**Content:**
```json
{
  "error": "Missing authorization header"
}
```
or
```json
{
  "valid": false,
  "error": "Invalid or expired session"
}
```

**Example:**
```bash
curl -X GET http://localhost:8080/verify \
  -H "Authorization: Bearer a1b2c3d4e5f6789..."
```

---

## Data Models

### UserPublicKey
```
{
  "y1": "hex",
  "y2": "hex",
  "salt": "hex"
}
```

### Proof
```
{
  "a1": "hex",       // g^k mod p
  "a2": "hex",       // h^k mod p
  "s":  "hex"        // (k - c·x) mod q
}
```

### Session
```cpp
struct Session {
    std::string username;  // Username associated with session
    uint64_t expiryTime;   // Unix timestamp when session expires
}
```

---

## Error Codes

| Code | Description |
|------|-------------|
| 200 | Success |
| 400 | Bad Request - Invalid input or malformed request |
| 401 | Unauthorized - Invalid credentials or expired session |
| 409 | Conflict - Resource already exists (e.g., duplicate username) |

---

## Security Considerations

### Session Management
- Session tokens are 256-bit random values encoded in hexadecimal
- Sessions expire after 1 hour (3600 seconds)
- Expired sessions are cleaned up automatically during verification

### Proof Validation
- Server issues one-time nonces to prevent replay attacks
- Nonces are valid for a short time (default: 5 minutes) and single-use
- Challenge is computed using SHA-256 hash of commitments, public keys, and nonce

### Password Security
- Passwords are never transmitted in plaintext to the server (only used for proof generation)
- Server never stores or sees user passwords
- Passwords are hashed with username and salt before use in cryptographic operations

### Parameter Security
- System uses 2048-bit safe primes (p = 2q + 1)
- Generators g and h are verified to be valid for the prime p
- All random values are generated using cryptographically secure RNG

---

## Rate Limiting

Currently, no rate limiting is implemented. In integrations, consider adding:
- Request rate limits per IP address
- Failed authentication attempt tracking
- Temporary account lockout after multiple failed attempts

---

## Example Workflows

### Complete Registration and Authentication Flow

1. **Register a new user:**
```bash
curl -X POST http://localhost:8080/register \
  -H "Content-Type: application/json" \
  -d '{"username": "alice", "y1": "<hex>", "y2": "<hex>", "salt": "<hex>"}'
```

Response:
```json
{
  "message": "User registered successfully",
  "username": "alice"
}
```

2. **Request a challenge (nonce):**
```bash
curl -X POST http://localhost:8080/challenge \
  -H "Content-Type: application/json" \
  -d '{"username": "alice"}'
```

Response (example):
```json
{
  "username": "alice",
  "y1": "...",
  "y2": "...",
  "salt": "...",
  "nonce": "...",
  "expires_at": 1730812345
}
```

3. **Compute proof locally and authenticate:**
```bash
curl -X POST http://localhost:8080/authenticate \
  -H "Content-Type: application/json" \
  -d '{"username": "alice", "a1": "<hex>", "a2": "<hex>", "s": "<hex>", "nonce": "<hex>"}'
```

Response:
```json
{
  "message": "Authentication successful",
  "token": "f4a3b2c1d5e6...",
  "username": "alice"
}
```

4. **Verify the session:**
```bash
curl -X GET http://localhost:8080/verify \
  -H "Authorization: Bearer f4a3b2c1d5e6..."
```

Response:
```json
{
  "valid": true,
  "message": "Session is valid"
}
```
