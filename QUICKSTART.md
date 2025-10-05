# Quick Start Guide

Choose your implementation and get started in minutes!

## Python Implementation (Easiest)

### 1. Install Dependencies
```bash
cd python
pip install -r requirements.txt
```

### 2. Start the Server
```bash
cd server
python main.py
```

Wait for the message: `Server starting on port 8080...` (may take 30-60 seconds on first start)

### 3. Use the Client (in a new terminal)
```bash
cd python/client

# Register a user
python cli_client.py register alice password123

# Login
python cli_client.py login alice password123

# Copy the token from the output and verify it
python cli_client.py verify <your-token-here>

Note: The CLI handles fetching `/params`, requesting a `/challenge` nonce, generating the proof client‑side, and submitting it to `/authenticate`.
```

### 4. Run Tests
```bash
cd python
pytest tests/ -v
```

---

## C++ Implementation (High Performance)

### 1. Install Dependencies (Ubuntu/Debian)
```bash
sudo apt-get update
sudo apt-get install -y \
    build-essential \
    cmake \
    libcrypto++-dev \
    libsqlite3-dev \
    pkg-config
```

### 2. Build the Project
```bash
cd cpp
mkdir build && cd build
cmake ..
make -j$(nproc)
```

### 3. Start the Server
```bash
./auth_server

# Optional: 4096-bit parameters (generation mode)
./auth_server --bits 4096 --params-mode generate
```

### 4. Use the Client (in a new terminal)
```bash
cd cpp/build

# Register a user
./auth_client register alice password123

# Login
./auth_client login alice password123

# Copy the token from the output and verify it
./auth_client verify <your-token-here>
```

### 5. Run Tests
```bash
./test_zkp
```

---

## API Usage Examples

### Using curl

```bash
# 1) Fetch parameters
curl -s http://localhost:8080/params | jq
# Sample response includes { p, q, g, h, bits, mode }

# 2) Client computes y1, y2, salt locally (use CLI instead of raw curl)
# Register (client-side proof keys)
curl -X POST http://localhost:8080/register \
  -H "Content-Type: application/json" \
  -d '{"username": "alice", "y1": "<hex>", "y2": "<hex>", "salt": "<hex>"}'

# 3) Get challenge (nonce)
curl -X POST http://localhost:8080/challenge \
  -H "Content-Type: application/json" \
  -d '{"username": "alice"}'

# 4) Client computes proof a1, a2, s using nonce (use CLI)

# 5) Authenticate with proof
curl -X POST http://localhost:8080/authenticate \
  -H "Content-Type: application/json" \
  -d '{"username": "alice", "a1": "<hex>", "a2": "<hex>", "s": "<hex>", "nonce": "<hex>"}'

# 6) Verify (replace TOKEN with token from authenticate response)
curl -X GET http://localhost:8080/verify \
  -H "Authorization: Bearer TOKEN"
```

### Using Python requests

```python
import requests

params = requests.get('http://localhost:8080/params').json()
# Compute y1,y2,salt client-side (use CLI or library)
# Register
requests.post('http://localhost:8080/register',
    json={'username': 'alice', 'y1': '<hex>', 'y2': '<hex>', 'salt': '<hex>'})

# Challenge
chal = requests.post('http://localhost:8080/challenge', json={'username': 'alice'}).json()
# Compute proof with chal['nonce'] (use CLI or library)
# Authenticate
auth = requests.post('http://localhost:8080/authenticate', json={
  'username': 'alice', 'a1': '<hex>', 'a2': '<hex>', 's': '<hex>', 'nonce': '<hex>'
})
token = auth.json()['token']

# Verify
response = requests.get('http://localhost:8080/verify',
    headers={'Authorization': f'Bearer {token}'})
print(response.json())
```

---

## Troubleshooting

### Python Version

**Problem:** `ModuleNotFoundError: No module named 'flask'`
```bash
pip install -r requirements.txt
```

**Problem:** Server takes a long time to start
- This is normal! Generating 2048-bit safe primes takes 30-60 seconds
- Only happens once per server startup

**Problem:** `ImportError: No module named zkp`
```bash
# Make sure you're in the correct directory
cd python/server  # for server
cd python/client  # for client
```

### C++ Version

**Problem:** `Package 'libcrypto++' not found`
```bash
sudo apt-get install libcrypto++-dev
```

**Problem:** `fatal error: httplib.h: No such file or directory`
```bash
# Download third-party headers
cd cpp/third_party
curl -L -o httplib.h https://raw.githubusercontent.com/yhirose/cpp-httplib/master/httplib.h
mkdir -p nlohmann
cd nlohmann
curl -L -o json.hpp https://raw.githubusercontent.com/nlohmann/json/develop/single_include/nlohmann/json.hpp
```

**Problem:** Build fails
```bash
# Clean and rebuild
cd cpp/build
rm -rf *
cmake ..
make -j$(nproc)
```

### General Issues

**Problem:** Connection refused
- Make sure the server is running
- Check that you're using the correct port (default: 8080)

**Problem:** Authentication failed with correct password
- Make sure you're using the same server instance that registered the user
- Database may have been reset - try registering again

---

## Next Steps

- Read the full [README.md](README.md) for detailed information
- Check [docs/API.md](docs/API.md) for complete API documentation
- Review the code to understand the ZKP protocol implementation
- Modify and extend for your use case

## Security Note

This is a proof-of-concept implementation for research and educational purposes. For integration use:

1. Add rate limiting
2. Implement HTTPS/TLS
3. Add proper logging and monitoring
4. Consider using pre-generated parameters
5. Add comprehensive input validation
6. Implement account lockout after failed attempts
