#ifndef MODMATH_HPP
#define MODMATH_HPP

#include "bigint.hpp"

// Modular Exponentiation: base^exp mod modulus
// Uses left-to-right binary square-and-multiply with Karatsuba multiply + Knuth
// division
BigInt modular_pow(const BigInt &base, const BigInt &exp,
                   const BigInt &modulus);

#endif
