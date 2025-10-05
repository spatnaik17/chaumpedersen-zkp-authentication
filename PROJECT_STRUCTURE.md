# Project Structure

This document provides a complete overview of the reorganized project structure.

## Directory Organization

The project is organized into **three main implementation directories** (C++, Python, and Rust) with shared documentation.

```
zkp-auth-system/
│
├── 📄 README.md                         # Main project documentation
├── 📄 QUICKSTART.md                     # Quick start guide (all implementations)
├── 📄 IMPLEMENTATION_COMPARISON.md      # Implementation comparison (C++ / Python / Rust)
├── 📄 PROJECT_STRUCTURE.md              # This file
├── 📄 claude.md                         # Original project specification
│
├── 📁 docs/                             # Shared Documentation
│   ├── 📄 INDEX.md                      # Documentation navigation hub
│   ├── 📄 ZKP_THEORY.md                 # Zero-Knowledge Proof theory
│   ├── 📄 CHAUM_PEDERSEN.md             # Chaum-Pedersen protocol details
│   ├── 📄 IMPLEMENTATION.md             # Mathematical implementation guide
│   └── 📄 API.md                        # REST API documentation
│
├── 📁 cpp/                              # C++ Implementation
│   ├── 📄 README.md                     # C++ specific guide
│   ├── 📄 CMakeLists.txt                # Build configuration
│   │
│   ├── 📁 src/                          # C++ Source Code
│   │   ├── 📁 zkp/                      # Zero-Knowledge Proof module
│   │   │   ├── 📄 chaum_pedersen.hpp
│   │   │   └── 📄 chaum_pedersen.cpp
│   │   │
│   │   ├── 📁 db/                       # Database layer
│   │   │   ├── 📄 user_database.hpp
│   │   │   └── 📄 user_database.cpp
│   │   │
│   │   ├── 📁 server/                   # HTTP Server
│   │   │   ├── 📄 auth_server.hpp
│   │   │   ├── 📄 auth_server.cpp
│   │   │   └── 📄 main.cpp              # Server entry point
│   │   │
│   │   └── 📁 client/                   # CLI Client
│   │       └── 📄 cli_client.cpp
│   │
│   ├── 📁 tests/                        # C++ Tests
│   │   └── 📄 test_zkp.cpp              # Catch2 test suite
│   │
│   ├── 📁 third_party/                  # Third-party libraries
│   │   ├── 📄 httplib.h                 # cpp-httplib (HTTP server)
│   │   └── 📁 nlohmann/
│   │       └── 📄 json.hpp              # JSON library
│   │
│   └── 📁 build/                        # Build directory (generated)
│       ├── 🔧 auth_server               # Server executable
│       ├── 🔧 auth_client               # Client executable
│       └── 🔧 test_zkp                  # Test executable
│
├── 📁 python/                           # Python Implementation
    ├── 📄 README.md                     # Python specific guide
    ├── 📄 requirements.txt              # Python dependencies
    ├── 📄 setup.py                      # Package setup
    ├── 📄 run_server.sh                 # Quick start script
    ├── 📄 run_tests.sh                  # Test runner script
    │
    ├── 📁 zkp/                          # ZKP Module
    │   ├── 📄 __init__.py
    │   └── 📄 chaum_pedersen.py         # Core ZKP implementation
    │
    ├── 📁 db/                           # Database Module
    │   ├── 📄 __init__.py
    │   └── 📄 user_database.py          # SQLite database layer
    │
    ├── 📁 server/                       # HTTP Server
    │   ├── 📄 __init__.py
    │   ├── 📄 auth_server.py            # Flask server
    │   └── 📄 main.py                   # Server entry point
    │
    ├── 📁 client/                       # CLI Client
    │   ├── 📄 __init__.py
    │   └── 📄 cli_client.py             # CLI implementation
    │
    └── 📁 tests/                        # Python Tests
        ├── 📄 __init__.py
        └── 📄 test_zkp.py               # Pytest test suite

└── 📁 rust/                             # Rust Implementation
    ├── 📄 README.md                     # Rust specific guide
    ├── 📄 Cargo.toml                    # Rust project config and deps
    ├── 📁 src/
    │   ├── 📄 lib.rs                    # Library root
    │   ├── 📁 zkp/                      # ZKP module
    │   │   └── 📄 mod.rs
    │   ├── 📁 db/                       # Database layer
    │   │   └── 📄 mod.rs
    │   ├── 📁 server/                   # Actix-web server
    │   │   └── 📄 mod.rs
    │   ├── 📁 client/                   # HTTP client helpers
    │   │   └── 📄 mod.rs
    │   └── 📁 bin/                      # Binaries
    │       ├── 📄 server.rs             # zkp-server
    │       └── 📄 client.rs             # zkp-client
    └── 📁 tests/
        └── 📄 integration_tests.rs      # Integration tests
```

## Notes on Contents

- Shared docs in `docs/` cover theory, protocol, implementation, and API.
- Three implementations (C++, Python, Rust) share the same REST API and database format.

## Key Files by Purpose

### Getting Started
- **QUICKSTART.md** - Fastest way to get running
- **README.md** - Project overview and features
- **docs/INDEX.md** - Documentation navigation

### Learning ZKP
- **docs/ZKP_THEORY.md** - Zero-Knowledge Proof fundamentals
- **docs/CHAUM_PEDERSEN.md** - Protocol specification
- **docs/IMPLEMENTATION.md** - Implementation with examples

### Using the System
- **docs/API.md** - REST API reference
- **cpp/README.md** - C++ usage guide
- **python/README.md** - Python usage guide
- **rust/README.md** - Rust usage guide

### Development
- **cpp/CMakeLists.txt** - C++ build configuration
- **python/setup.py** - Python package setup
- **python/requirements.txt** - Python dependencies

### Core Implementation Files

#### C++ Core Files
```
cpp/src/zkp/chaum_pedersen.cpp    # ZKP implementation (~200 lines)
cpp/src/db/user_database.cpp      # Database layer (~150 lines)
cpp/src/server/auth_server.cpp    # HTTP server (~250 lines)
cpp/src/client/cli_client.cpp     # CLI client (~200 lines)
```

#### Python Core Files
```
python/zkp/chaum_pedersen.py      # ZKP implementation (~180 lines)
python/db/user_database.py        # Database layer (~90 lines)
python/server/auth_server.py      # Flask server (~150 lines)
python/client/cli_client.py       # CLI client (~160 lines)
```

#### Rust Core Files
```
rust/src/zkp/mod.rs              # ZKP implementation (~300 lines)
rust/src/db/mod.rs               # Database layer (~150 lines)
rust/src/server/mod.rs           # Actix-web server (~250 lines)
rust/src/client/mod.rs           # HTTP client (~180 lines)
rust/src/bin/server.rs           # Server entry point
rust/src/bin/client.rs           # Client entry point
```

## Module Dependencies

### C++ Dependencies
```
External:
  - Crypto++ (libcrypto++)
  - SQLite3
  - cpp-httplib (included)
  - nlohmann/json (included)
  - Catch2 (optional, for tests)

Internal:
  auth_server → zkp + db
  auth_client → (standalone)
  test_zkp    → zkp + db
```

### Python Dependencies
```
External:
  - Flask (HTTP server)
  - requests (HTTP client)
  - sympy (prime generation)
  - pytest (testing)

Internal:
  server → zkp + db
  client → (standalone)
  tests  → zkp + db
```

### Rust Dependencies
```
External:
  - num-bigint, sha2, rand (crypto primitives)
  - rusqlite (SQLite)
  - actix-web (HTTP server)
  - reqwest (HTTP client)
  - clap (CLI)

Internal:
  server → zkp + db
  client → (standalone)
  tests  → zkp + db
```
## Build Outputs

### C++ Build
```
cpp/build/
  ├── auth_server         # HTTP server (production)
  ├── auth_client         # CLI client
  ├── test_zkp            # Test suite
  └── libzkp_auth_lib.a   # Static library
```

### Python "Build"
```
python/
  ├── *.pyc files         # Bytecode (generated)
  └── __pycache__/        # Cache directory (generated)
```

## Data Files

### Database
```
users.db                  # SQLite database (created at runtime)
                          # Shared format across C++, Python, and Rust
```

### Session Storage
```
In-memory only            # Session tokens stored in RAM
                          # Not persisted to disk
```

## Documentation Size

| Document | Lines | Topic |
|----------|-------|-------|
| **ZKP_THEORY.md** | ~550 | Theory and foundations |
| **CHAUM_PEDERSEN.md** | ~650 | Protocol details |
| **IMPLEMENTATION.md** | ~500 | Implementation guide |
| **API.md** | ~400 | API reference |
| **README.md** | ~400 | Main documentation |
| **QUICKSTART.md** | ~200 | Quick start |
| **Total** | ~2700 | All docs |

## Code Statistics

### Lines of Code (Approximate)

#### C++ Implementation
```
Source Code:      ~1200 lines
Header Files:     ~200 lines
Tests:            ~150 lines
Total:            ~1550 lines
```

#### Python Implementation
```
Source Code:      ~800 lines
Tests:            ~120 lines
Total:            ~920 lines
```

#### Rust Implementation
```
Source Code:      ~1100 lines
Tests:            ~100 lines
Total:            ~1200 lines
```

#### Documentation
```
Markdown Docs:    ~2700 lines
Comments (C++):   ~300 lines
Comments (Python): ~200 lines
Total:            ~3200 lines
```

## Navigation Guide

### I Want to...

**Get started quickly**
→ Start with `QUICKSTART.md`

**Understand the theory**
→ Read `docs/ZKP_THEORY.md` → `docs/CHAUM_PEDERSEN.md`

**See implementation details**
→ Read `docs/IMPLEMENTATION.md`

**Use the API**
→ Read `docs/API.md`

**Build C++ version**
→ Read `cpp/README.md`

**Run Python version**
→ Read `python/README.md`

**Compare implementations**
→ Read `IMPLEMENTATION_COMPARISON.md`

**Find all docs**
→ Start at `docs/INDEX.md`

## Maintenance

### Adding New Features

1. **Update both implementations** (C++ and Python)
2. **Add tests** in respective test files
3. **Update API.md** if API changes
4. **Update README.md** if features change
5. **Consider updating theory docs** if protocol changes

### Documentation Updates

1. Keep `docs/INDEX.md` updated with new docs
2. Update version numbers in all docs
3. Keep code examples synchronized
4. Update this file if structure changes

## Version History

- **v1.0.0** (2025-10-05) - Initial organized release
  - Separated C++ and Python into distinct directories
  - Created comprehensive documentation
  - Added ZKP theory and protocol docs
  - Added implementation guides

## Design Principles

The project structure follows these principles:

1. **Clear Separation**: C++ and Python implementations are separate
2. **Shared Docs**: Common documentation in `docs/`
3. **Self-Contained**: Each implementation can be used independently
4. **Minimal Dependencies**: External dependencies kept to minimum
5. **Educational**: Structure supports learning and understanding
6. **Professional**: Ready for both research and integration

## Notes

- Both implementations are API-compatible
- Database format is shared (can use same DB file)
- Documentation applies to both implementations
- Tests are comprehensive for both versions
- Build systems are independent (CMake vs pip)

---

For more information, see:
- Main documentation: [README.md](README.md)
- Quick start: [QUICKSTART.md](QUICKSTART.md)
- All docs index: [docs/INDEX.md](docs/INDEX.md)
### Rust Build
```
rust/target/
  ├── release/
  │   ├── zkp-server            # HTTP server
  │   └── zkp-client            # CLI client
  └── debug/                    # Debug builds
```
