#include "../include/bigint.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

BigInt::BigInt() : negative(false)
{
    limbs.reserve(64); // pre-allocates space for 64 elements (64 limbs = 2048 bits)
}

BigInt::BigInt(int64_t n) : negative(n < 0)
{
    limbs.reserve(64);
    uint64_t abs_n = std::abs(n);
    if (abs_n > 0)
    {
        limbs.push_back(static_cast<uint32_t>(abs_n & 0xFFFFFFFF)); //  store lower 32 bits
        if (abs_n >> 32)
            limbs.push_back(static_cast<uint32_t>(abs_n >> 32)); // store upper 32 bits
    }
}

// remove trailing zeros that results from doing operation (+  - *)
void BigInt::trim()
{
    while (limbs.size() > 1 && limbs.back() == 0) // remove trailing zeros
    {
        limbs.pop_back();
    }
    if (limbs.empty())
    {
        limbs.push_back(0);
        negative = false;
    }
    if (limbs.size() == 1 && limbs[0] == 0) // fix negative zero
        negative = false;
}

// >>>*** BigInt Core Engine (Unsigned Operations) ***<<<

int BigInt::compareUnsigned(const BigInt &a, const BigInt &b)
/*
return value:
-1 → a < b
 0 → a == b
 1 → a > b
*/
{
    if (a.limbs.size() != b.limbs.size())
        return a.limbs.size() < b.limbs.size() ? -1 : 1;
    for (int i = a.limbs.size() - 1; i >= 0; i--)
    {
        if (a.limbs[i] != b.limbs[i])
            return a.limbs[i] < b.limbs[i] ? -1 : 1;
    }
    return 0;
}

BigInt BigInt::addUnsigned(const BigInt &a, const BigInt &b)
/*
example:
a = [5, 1]   → 1·2^32 + 5
b = [7]      → 7

a + b = (1·2^32 + 5) + 7 = 1·2^32 + 12

i = 0: sum = 5 + 7 + 0 = 12 -> res=12, carry=0
i = 1: sum = 1 + 0 + 0 = 1  -> res=12, carry=1

res=[12, 1]
*/
{
    BigInt res;
    uint64_t carry = 0;
    size_t n = std::max(a.limbs.size(), b.limbs.size());
    for (size_t i = 0; i < n || carry; i++)
    {
        uint64_t valA = (i < a.limbs.size() ? (uint64_t)a.limbs[i] : 0);
        uint64_t valB = (i < b.limbs.size() ? (uint64_t)b.limbs[i] : 0);
        uint64_t sum = valA + valB + carry;
        res.limbs.push_back(static_cast<uint32_t>(sum & 0xFFFFFFFF));
        carry = sum >> 32;
    }
    return res;
}

BigInt BigInt::subUnsigned(const BigInt &a, const BigInt &b)
{
    // assumes a >= b
    BigInt res;
    int64_t borrow = 0;
    for (size_t i = 0; i < a.limbs.size(); i++)
    {
        int64_t sub = (int64_t)a.limbs[i] - borrow - (i < b.limbs.size() ? b.limbs[i] : 0);
        if (sub < 0)
        {
            sub += 0x100000000;
            borrow = 1;
        }
        else
        {
            borrow = 0;
        }
        res.limbs.push_back(static_cast<uint32_t>(sub));
    }
    res.trim();
    return res;
}

// >>>***  Arithmetic ***<<<
BigInt BigInt::operator+(const BigInt &other) const
{
    if (negative == other.negative)
    {
        BigInt res = addUnsigned(*this, other);
        res.negative = negative;
        return res;
    }
    if (compareUnsigned(*this, other) >= 0)
    {
        BigInt res = subUnsigned(*this, other);
        res.negative = negative;
        return res;
    }
    else
    {
        BigInt res = subUnsigned(other, *this);
        res.negative = other.negative;
        return res;
    }
}

BigInt BigInt::operator-(const BigInt &other) const
/*
a, b -> a, -b -> a.operator+(-b)
*/
{
    BigInt temp = other;
    temp.negative = !other.negative;
    return *this + temp;
}

// >>>***  Conversion / Serialization ***<<<
std::string BigInt::to_hex() const
{
    if (limbs.empty() || (limbs.size() == 1 && limbs[0] == 0))
        return "0";
    std::stringstream ss;
    if (negative)
        ss << "-";
    ss << std::hex << limbs.back(); // limbs are little-endian -> output is big-endian
    for (int i = limbs.size() - 2; i >= 0; i--)
    {
        ss << std::setfill('0') << std::setw(8) << limbs[i];
    }
    return ss.str();
}

// >>>***  Basic Comparison ***<<<
bool BigInt::operator==(const BigInt &other) const
{
    return negative == other.negative && compareUnsigned(*this, other) == 0;
}

bool BigInt::operator<(const BigInt &other) const
{
    if (negative != other.negative)
        return negative;
    if (negative)
        return compareUnsigned(*this, other) > 0;
    return compareUnsigned(*this, other) < 0;
}