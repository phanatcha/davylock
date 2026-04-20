#ifndef PRIME_HPP
#define PRIME_HPP

#include "bigint.hpp"

// OpenSSL is required for RAND_bytes
#include <openssl/rand.h>

// Generates a cryptographically secure random BigInt with a specified limit
BigInt generate_random_bigint(size_t bit_length, bool force_odd = true,
                              bool force_msb = true);

// Evaluates primality against 40 rounds of the Miller-Rabin test
bool miller_rabin(const BigInt &n, int k = 40);

// Spawns candidates and evaluates them in a continuous loop until a prime is
// verified
BigInt generate_random_prime(size_t bit_length);

#endif
