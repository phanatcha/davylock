#include "../include/modmath.hpp"
#include <stdexcept>

// >>>*** Simple fast modular exponentiation ***<<<
// Uses direct (a * b) % n with Karatsuba multiply + Knuth division.
// This is faster than Montgomery for our BigInt implementation because
// Knuth Algorithm D is very efficient, and we avoid the expensive
// Montgomery context setup (R^2 mod n, modular inverse, etc).

BigInt modular_pow(const BigInt &base, const BigInt &exp,
                   const BigInt &modulus) {
  if (modulus.limbs.empty() ||
      (modulus.limbs.size() == 1 && modulus.limbs[0] == 0)) {
    throw std::invalid_argument("Modulus cannot be zero");
  }

  if (modulus == BigInt(1))
    return BigInt(0);

  BigInt result(1);
  BigInt b = base % modulus;

  // Left-to-right binary square-and-multiply
  // Find the highest set bit
  bool started = false;
  for (int i = exp.limbs.size() - 1; i >= 0; i--) {
    for (int j = 31; j >= 0; j--) {
      if (!started) {
        if ((exp.limbs[i] >> j) & 1) {
          result = b;
          started = true;
        }
        continue;
      }

      // Square
      result = (result * result) % modulus;

      // Multiply if bit is set
      if ((exp.limbs[i] >> j) & 1) {
        result = (result * b) % modulus;
      }
    }
  }

  return result;
}
