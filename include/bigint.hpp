#ifndef BIGINT_HPP
#define BIGINT_HPP

#include <vector>
#include <string>
#include <stdint.h>
#include <iostream>

class BigInt
{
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

    // Bitwise/Shifts
    BigInt operator<<(size_t n_limbs) const;
    BigInt operator>>(size_t n_limbs) const;

    void trim();
    std::string to_hex() const;

private:
    static int compareUnsigned(const BigInt &a, const BigInt &b);
    static BigInt addUnsigned(const BigInt &a, const BigInt &b);
    static BigInt subUnsigned(const BigInt &a, const BigInt &b);
};

#endif