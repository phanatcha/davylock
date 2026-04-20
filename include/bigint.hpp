#ifndef BIGINT_HPP
#define BIGINT_HPP

#include <iostream>
#include <stdint.h>
#include <string>
#include <vector>

class BigInt {
public:
  std::vector<uint32_t> limbs;
  bool negative;

  BigInt();
  BigInt(int64_t n);

  // Comparison
  bool operator==(const BigInt &other) const;
  bool operator<(const BigInt &other) const;
  bool operator>(const BigInt &other) const;

  // Arithmetic
  BigInt operator+(const BigInt &other) const;
  BigInt operator-(const BigInt &other) const;
  BigInt operator*(const BigInt &other) const;
  BigInt operator/(const BigInt &other) const;
  BigInt operator%(const BigInt &other) const;

  // Bitwise/Shifts
  BigInt operator<<(size_t shift_bits) const;
  BigInt operator>>(size_t shift_bits) const;
  BigInt operator&(const BigInt &other) const;
  BigInt operator|(const BigInt &other) const;
  BigInt operator~() const;

  void trim();
  std::string to_hex() const;

private:
  static int compareUnsigned(const BigInt &a, const BigInt &b);
  static BigInt addUnsigned(const BigInt &a, const BigInt &b);
  static BigInt subUnsigned(const BigInt &a, const BigInt &b);
  static BigInt schoolbookMultiply(const BigInt &a, const BigInt &b);
  static BigInt karatsubaMultiply(const BigInt &a, const BigInt &b);
  static void divideUnsigned(const BigInt &dividend, const BigInt &divisor,
                             BigInt &quotient, BigInt &remainder);
};

#endif