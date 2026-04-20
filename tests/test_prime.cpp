#include "../include/bigint.hpp"
#include "../include/prime.hpp"
#include <cassert>
#include <iostream>

void test_known_primes();
void test_prime_generation();

int main() {
  test_known_primes();
  test_prime_generation();
  std::cout << "All Prime tests passed." << std::endl;
  return 0;
}

void test_known_primes() {
  // Small known primes
  assert(miller_rabin(BigInt(2)) == true);
  assert(miller_rabin(BigInt(3)) == true);
  assert(miller_rabin(BigInt(4)) == false);
  assert(miller_rabin(BigInt(5)) == true);
  assert(miller_rabin(BigInt(17)) == true);
  assert(miller_rabin(BigInt(19)) == true);
  assert(miller_rabin(BigInt(21)) == false); // 3 * 7
  assert(miller_rabin(BigInt(97)) == true);
  assert(miller_rabin(BigInt(100)) == false);

  // Carmichael Number test (561 = 3 * 11 * 17)
  // Fermat primality test fails this, Miller-Rabin should catch it as composite
  assert(miller_rabin(BigInt(561)) == false);

  // A slightly larger prime
  assert(miller_rabin(BigInt(7919)) == true); // 1000th prime

  std::cout << "Known primes evaluation passed!" << std::endl;
}

void test_prime_generation() {
  // Generating a 256-bit prime to test performance and validity without taking
  // too long
  BigInt prime = generate_random_prime(256);

  // Validate it's correctly odd
  assert((prime.limbs[0] & 1) == 1);

  // Validate size (256 bits = 32 bytes = 8 limbs, or 1 limb if 512 bits)
  // Wait, 256 bits = 8 limbs of 32 bits
  assert(prime.limbs.size() == 8);

  // Validate MSB is set (limbs[7] top bit is 1)
  // Actually the logic forces top two bits to 1, so top bit is strictly 1.
  assert((prime.limbs[7] >> 31) == 1);

  // Second check that it passes miller rabin
  assert(miller_rabin(prime, 40) == true);

  std::cout << "256-bit Random Prime Generation passed!" << std::endl;
}
