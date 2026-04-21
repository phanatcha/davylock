# 🔐 DavyLock

A zero-trust file encryption CLI tool built from scratch in C++17. DavyLock implements hybrid RSA + AES-256-GCM encryption with hand-built cryptographic primitives — including arbitrary-precision arithmetic, modular exponentiation, and Miller-Rabin prime generation.

## Features

- **Custom BigInt engine** — Arbitrary-precision integer arithmetic with Karatsuba multiplication and Knuth's Algorithm D division
- **RSA key generation** — 1024-bit primes via Miller-Rabin primality testing with small-prime sieve optimization
- **Hybrid encryption** — RSA-OAEP wraps a per-file AES-256-GCM key for the best of both worlds
- **Authenticated encryption** — GCM authentication tags detect any ciphertext tampering
- **Secure memory handling** — `OPENSSL_cleanse` on all sensitive key material after use
- **Custom binary format** — `.davy` file format with magic bytes, versioning, and structured headers

## Architecture

```
DavyLock/
├── include/
│   ├── bigint.hpp       ← BigInt class + arithmetic ops
│   ├── modmath.hpp      ← Modular exponentiation (square-and-multiply)
│   ├── prime.hpp        ← Miller-Rabin + prime generation
│   ├── rsa.hpp          ← Key gen, OAEP, encrypt/decrypt
│   ├── aes.hpp          ← AES-256-GCM via OpenSSL EVP
│   ├── format.hpp       ← .davy file header structs
│   └── davy.hpp         ← Top-level public API
├── src/
│   ├── bigint.cpp       ← Karatsuba multiply + Knuth Algorithm D division
│   ├── modmath.cpp      ← Direct modular exponentiation
│   ├── prime.cpp        ← Small-prime sieve + Miller-Rabin loop
│   ├── rsa.cpp          ← Extended Euclidean Algorithm, RSA-OAEP
│   ├── aes.cpp          ← EVP encrypt/decrypt
│   ├── format.cpp       ← Serialize/deserialize keys + headers
│   ├── davy.cpp         ← Hybrid encryption orchestration
│   ├── cloud.cpp        ← AWS SDK S3 cloud upload
│   └── main.cpp         ← CLI entry point
├── tests/
│   ├── test_bigint.cpp  ← Arithmetic, shift, and comparison tests
│   ├── test_modmath.cpp ← Modular exponentiation tests
│   ├── test_prime.cpp   ← Primality + prime generation tests
│   ├── test_rsa.cpp     ← EEA + RSA roundtrip + OAEP tests
│   └── test_aes.cpp     ← AES-GCM roundtrip + tamper detection
├── keys/                ← Generated key files (.gitignored)
└── CMakeLists.txt
```

## How It Works

DavyLock uses a **hybrid encryption** scheme:

1. A random 256-bit AES key and 96-bit IV are generated per file using OpenSSL's CSPRNG
2. The file is encrypted with **AES-256-GCM** (providing both confidentiality and integrity)
3. The AES key is encrypted with **RSA-OAEP** using the recipient's public key
4. Everything is packed into a `.davy` binary file

```
.davy File Format

Magic        (4B)  : "DAVY"
Version      (1B)
Key Length   (2B)
RSA Key      (var) : RSA-OAEP encrypted AES key
IV           (12B)
Auth Tag     (16B) : GCM authentication tag
Ciphertext   (var) : AES-256-GCM encrypted data
```

## Prerequisites

- **C++17** compiler (GCC, Clang, or MSVC)
- **OpenSSL 3.x** development libraries
- **CMake** 3.10+

### macOS (Homebrew)
```bash
brew install openssl cmake
```

### Ubuntu/Debian
```bash
sudo apt install libssl-dev cmake build-essential
```

## Building

```bash
mkdir build && cd build
cmake ..
make
```

Or compile directly:
```bash
g++ -O3 -std=c++17 src/*.cpp -lcrypto -o davy
```

## Usage
### Before We Start
- Add some text in secret.txt (Don't forget to save it!)
- Make sure you already build the project

### Generate RSA Keypair
```bash
cd .. # if you are in build directory, change to root directory
./build/davy keygen --out keys/
```
Creates `keys/pub.davy` (public key) and `keys/priv.davy` (private key).

### Encrypt a File
```bash
./build/davy encrypt --pub keys/pub.davy secret.txt
```

### Decrypt a File
```bash
./build/davy decrypt --priv keys/priv.davy secret.txt.davy
```

### Push to Cloud (S3)
```bash
./build/davy cloud-push my-secure-bucket secret.txt.davy
```

### Pull from Cloud (S3)
```bash
./build/davy cloud-pull my-secure-bucket secret.txt.davy downloaded.davy
```

## Running Tests

```bash
# BigInt arithmetic
g++ -O3 -std=c++17 tests/test_bigint.cpp src/bigint.cpp -o test_bigint && ./test_bigint

# Modular exponentiation
g++ -O3 -std=c++17 tests/test_modmath.cpp src/bigint.cpp src/modmath.cpp -o test_modmath && ./test_modmath

# Prime generation (requires OpenSSL)
g++ -O3 -std=c++17 tests/test_prime.cpp src/bigint.cpp src/modmath.cpp src/prime.cpp -lcrypto -o test_prime && ./test_prime

# RSA operations (requires OpenSSL)
g++ -O3 -std=c++17 tests/test_rsa.cpp src/bigint.cpp src/modmath.cpp src/prime.cpp src/rsa.cpp -lcrypto -o test_rsa && ./test_rsa

# AES-256-GCM (requires OpenSSL)
g++ -O3 -std=c++17 tests/test_aes.cpp src/aes.cpp -lcrypto -o test_aes && ./test_aes
```

## What's Built From Scratch vs. OpenSSL

| Component | Implementation |
|-----------|---------------|
| BigInt arithmetic | **From scratch** — Karatsuba multiplication, Knuth's Algorithm D division |
| Modular exponentiation | **From scratch** — Left-to-right square-and-multiply |
| Prime generation | **From scratch** — Miller-Rabin with small-prime sieve |
| RSA key operations | **From scratch** — Extended Euclidean Algorithm for key derivation |
| RSA-OAEP padding | **OpenSSL** — `RSA_padding_add/check_PKCS1_OAEP` for the padding format only; actual `m^e mod n` uses our BigInt |
| AES-256-GCM | **OpenSSL** — EVP high-level API |
| CSPRNG | **OpenSSL** — `RAND_bytes` |

## Security Considerations

| Measure | Implementation |
|---------|---------------|
| Key material erasure | `OPENSSL_cleanse()` on all AES keys, IVs, and RSA intermediates |
| OAEP padding | Prevents deterministic RSA / Bleichenbacher attacks |
| Fresh IV per file | Prevents catastrophic GCM keystream reuse |
| Prime distance check | `\|p - q\| > 2^(prime_len - 100)` prevents Fermat factorization |
| GCM authentication | Detects any ciphertext tampering before returning plaintext |

> ⚠️ **Educational project** — This tool was built to learn cryptographic fundamentals. For production use, prefer established libraries like OpenSSL, libsodium, or age.

## License

MIT
