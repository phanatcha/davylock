#include "../include/bigint.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

BigInt::BigInt() : negative(false) {
  limbs.reserve(
      64); // pre-allocates space for 64 elements (64 limbs = 2048 bits)
}

BigInt::BigInt(int64_t n) : negative(n < 0) {
  limbs.reserve(64);
  uint64_t abs_n = std::abs(n);
  if (abs_n > 0) {
    limbs.push_back(
        static_cast<uint32_t>(abs_n & 0xFFFFFFFF)); //  store lower 32 bits
    if (abs_n >> 32)
      limbs.push_back(
          static_cast<uint32_t>(abs_n >> 32)); // store upper 32 bits
  } else {
    limbs.push_back(0);
    negative = false;
  }
}

// remove trailing zeros that results from doing operation (+  - *)
void BigInt::trim() {
  while (limbs.size() > 1 && limbs.back() == 0) // remove trailing zeros
  {
    limbs.pop_back();
  }
  if (limbs.empty()) {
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
  for (int i = a.limbs.size() - 1; i >= 0; i--) {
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
  for (size_t i = 0; i < n || carry; i++) {
    uint64_t valA = (i < a.limbs.size() ? (uint64_t)a.limbs[i] : 0);
    uint64_t valB = (i < b.limbs.size() ? (uint64_t)b.limbs[i] : 0);
    uint64_t sum = valA + valB + carry;
    res.limbs.push_back(static_cast<uint32_t>(sum & 0xFFFFFFFF));
    carry = sum >> 32;
  }
  return res;
}

BigInt BigInt::subUnsigned(const BigInt &a, const BigInt &b) {
  // assumes a >= b
  BigInt res;
  int64_t borrow = 0;
  for (size_t i = 0; i < a.limbs.size(); i++) {
    int64_t sub =
        (int64_t)a.limbs[i] - borrow - (i < b.limbs.size() ? b.limbs[i] : 0);
    if (sub < 0) {
      sub += 0x100000000;
      borrow = 1;
    } else {
      borrow = 0;
    }
    res.limbs.push_back(static_cast<uint32_t>(sub));
  }
  res.trim();
  return res;
}

// >>>***  Arithmetic ***<<<
BigInt BigInt::operator+(const BigInt &other) const {
  if (negative == other.negative) {
    BigInt res = addUnsigned(*this, other);
    res.negative = negative;
    return res;
  }
  if (compareUnsigned(*this, other) >= 0) {
    BigInt res = subUnsigned(*this, other);
    res.negative = negative;
    return res;
  } else {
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
std::string BigInt::to_hex() const {
  if (limbs.empty() || (limbs.size() == 1 && limbs[0] == 0))
    return "0";
  std::stringstream ss;
  if (negative)
    ss << "-";
  ss << std::hex
     << limbs.back(); // limbs are little-endian -> output is big-endian
  for (int i = limbs.size() - 2; i >= 0; i--) {
    ss << std::setfill('0') << std::setw(8) << limbs[i];
  }
  return ss.str();
}

// >>>***  Basic Comparison ***<<<
bool BigInt::operator==(const BigInt &other) const {
  return negative == other.negative && compareUnsigned(*this, other) == 0;
}

bool BigInt::operator<(const BigInt &other) const {
  if (negative != other.negative)
    return negative;
  if (negative)
    return compareUnsigned(*this, other) > 0;
  return compareUnsigned(*this, other) < 0;
}

bool BigInt::operator>(const BigInt &other) const {
  if (negative != other.negative)
    return !negative;
  if (negative)
    return compareUnsigned(*this, other) < 0;
  return compareUnsigned(*this, other) > 0;
}

// >>>*** Multiplication ***<<<
BigInt BigInt::schoolbookMultiply(const BigInt &a, const BigInt &b) {
  BigInt res;
  if (a.limbs.empty() || b.limbs.empty())
    return res;

  res.limbs.assign(a.limbs.size() + b.limbs.size(), 0);
  for (size_t i = 0; i < a.limbs.size(); i++) {
    uint64_t carry = 0;
    for (size_t j = 0; j < b.limbs.size(); j++) {
      uint64_t prod =
          (uint64_t)a.limbs[i] * b.limbs[j] + res.limbs[i + j] + carry;
      res.limbs[i + j] = static_cast<uint32_t>(prod & 0xFFFFFFFF);
      carry = prod >> 32;
    }
    res.limbs[i + b.limbs.size()] += static_cast<uint32_t>(carry);
  }
  res.trim();
  return res;
}

BigInt BigInt::karatsubaMultiply(const BigInt &a, const BigInt &b) {
  size_t n = std::max(a.limbs.size(), b.limbs.size());
  if (n <= 2) {
    return schoolbookMultiply(a, b);
  }

  n = (n / 2) + (n % 2); // Split at roughly half

  BigInt a_lo, a_hi, b_lo, b_hi;
  if (a.limbs.size() > n) {
    a_lo.limbs.assign(a.limbs.begin(), a.limbs.begin() + n);
    a_hi.limbs.assign(a.limbs.begin() + n, a.limbs.end());
  } else {
    a_lo = a;
  }

  if (b.limbs.size() > n) {
    b_lo.limbs.assign(b.limbs.begin(), b.limbs.begin() + n);
    b_hi.limbs.assign(b.limbs.begin() + n, b.limbs.end());
  } else {
    b_lo = b;
  }

  a_lo.trim();
  a_hi.trim();
  b_lo.trim();
  b_hi.trim();

  BigInt z0 = karatsubaMultiply(a_lo, b_lo);
  BigInt z2 = karatsubaMultiply(a_hi, b_hi);

  BigInt sum_a = addUnsigned(a_lo, a_hi);
  BigInt sum_b = addUnsigned(b_lo, b_hi);
  BigInt z1 = karatsubaMultiply(sum_a, sum_b);

  z1 = subUnsigned(z1, z0);
  z1 = subUnsigned(z1, z2);

  // Combine: z2 * B^(2n) + z1 * B^n + z0
  BigInt res;
  // We can do this efficiently using shift operator we will implement next
  size_t shift_n = n * 32;
  z2 = z2 << (shift_n * 2);
  z1 = z1 << shift_n;

  res = addUnsigned(z2, z1);
  res = addUnsigned(res, z0);
  res.trim();
  return res;
}

BigInt BigInt::operator*(const BigInt &other) const {
  BigInt res = karatsubaMultiply(*this, other);
  if (!res.limbs.empty() && !(res.limbs.size() == 1 && res.limbs[0] == 0)) {
    res.negative = (negative != other.negative);
  } else {
    res.negative = false;
  }
  return res;
}

// >>>*** Bitwise Shifts ***<<<
BigInt BigInt::operator<<(size_t shift_bits) const {
  if (limbs.empty() || (limbs.size() == 1 && limbs[0] == 0) || shift_bits == 0)
    return *this;

  BigInt res;
  res.negative = negative;
  size_t limb_shift = shift_bits / 32;
  size_t bit_shift = shift_bits % 32;

  res.limbs.assign(limb_shift, 0); // pad lower limbs with zeros

  if (bit_shift == 0) {
    res.limbs.insert(res.limbs.end(), limbs.begin(), limbs.end());
  } else {
    uint32_t carry = 0;
    for (size_t i = 0; i < limbs.size(); i++) {
      uint32_t val = (limbs[i] << bit_shift) | carry;
      carry = limbs[i] >> (32 - bit_shift);
      res.limbs.push_back(val);
    }
    if (carry > 0)
      res.limbs.push_back(carry);
  }
  res.trim();
  return res;
}

BigInt BigInt::operator>>(size_t shift_bits) const {
  if (limbs.empty() || (limbs.size() == 1 && limbs[0] == 0) || shift_bits == 0)
    return *this;

  size_t limb_shift = shift_bits / 32;
  size_t bit_shift = shift_bits % 32;

  if (limb_shift >= limbs.size())
    return BigInt(0);

  BigInt res;
  res.negative = negative;

  if (bit_shift == 0) {
    res.limbs.assign(limbs.begin() + limb_shift, limbs.end());
  } else {
    uint32_t carry = 0;
    for (int i = limbs.size() - 1; i >= (int)limb_shift; i--) {
      uint32_t val = (limbs[i] >> bit_shift) | carry;
      carry = limbs[i] << (32 - bit_shift);
      res.limbs.push_back(val);
    }
    std::reverse(res.limbs.begin(), res.limbs.end());
  }
  res.trim();
  return res;
}

// >>>*** Division and Modulo (Knuth's Algorithm D) ***<<<
void BigInt::divideUnsigned(const BigInt &dividend, const BigInt &divisor,
                            BigInt &quotient, BigInt &remainder) {
  if (divisor.limbs.empty() ||
      (divisor.limbs.size() == 1 && divisor.limbs[0] == 0)) {
    throw std::invalid_argument("Division by zero in BigInt");
  }

  quotient = BigInt(0);
  remainder = BigInt(0);

  if (compareUnsigned(dividend, divisor) < 0) {
    remainder = dividend;
    return;
  }

  const uint64_t base = 1ULL << 32;
  size_t n = divisor.limbs.size();

  // ── Fast path: single-limb divisor ──
  if (n == 1) {
    uint32_t d = divisor.limbs[0];
    quotient.limbs.resize(dividend.limbs.size(), 0);
    uint64_t rem = 0;
    for (int i = dividend.limbs.size() - 1; i >= 0; i--) {
      uint64_t cur = (rem << 32) | dividend.limbs[i];
      quotient.limbs[i] = static_cast<uint32_t>(cur / d);
      rem = cur % d;
    }
    remainder.limbs = {static_cast<uint32_t>(rem)};
    quotient.trim();
    remainder.trim();
    return;
  }

  // ── Knuth's Algorithm D (base-2^32 long division) ──
  size_t m = dividend.limbs.size() - n;

  // D1: Normalize — shift so the leading digit of divisor >= base/2
  int shift = 0;
  {
    uint32_t top = divisor.limbs[n - 1];
    while ((top & (1U << 31)) == 0) {
      top <<= 1;
      shift++;
    }
  }

  // Create normalized copies u and v operating on raw limb vectors
  std::vector<uint32_t> v(n, 0);
  std::vector<uint32_t> u(dividend.limbs.size() + 1, 0);

  if (shift > 0) {
    uint32_t carry = 0;
    for (size_t i = 0; i < n; i++) {
      uint64_t tmp = ((uint64_t)divisor.limbs[i] << shift) | carry;
      v[i] = static_cast<uint32_t>(tmp);
      carry = static_cast<uint32_t>(tmp >> 32);
    }
    carry = 0;
    for (size_t i = 0; i < dividend.limbs.size(); i++) {
      uint64_t tmp = ((uint64_t)dividend.limbs[i] << shift) | carry;
      u[i] = static_cast<uint32_t>(tmp);
      carry = static_cast<uint32_t>(tmp >> 32);
    }
    u[dividend.limbs.size()] = carry;
  } else {
    for (size_t i = 0; i < n; i++)
      v[i] = divisor.limbs[i];
    for (size_t i = 0; i < dividend.limbs.size(); i++)
      u[i] = dividend.limbs[i];
    u[dividend.limbs.size()] = 0;
  }

  quotient.limbs.assign(m + 1, 0);

  // D2–D7: Main loop — one iteration per quotient limb
  for (int j = m; j >= 0; j--) {
    // D3: Estimate quotient digit q̂
    uint64_t qhat, rhat;
    uint64_t two_digits = ((uint64_t)u[j + n] << 32) | u[j + n - 1];
    qhat = two_digits / v[n - 1];
    rhat = two_digits % v[n - 1];

    // Refine q̂ (at most 2 corrections)
    while (qhat >= base ||
           qhat * (uint64_t)v[n - 2] > base * rhat + u[j + n - 2]) {
      qhat--;
      rhat += v[n - 1];
      if (rhat >= base)
        break;
    }

    // D4: Multiply and subtract  u[j..j+n] -= q̂ × v
    int64_t borrow = 0;
    for (size_t i = 0; i < n; i++) {
      uint64_t prod = qhat * (uint64_t)v[i];
      int64_t diff = (int64_t)u[j + i] - (int64_t)(prod & 0xFFFFFFFF) - borrow;
      u[j + i] = static_cast<uint32_t>(diff & 0xFFFFFFFF);
      borrow = (int64_t)(prod >> 32) - (diff >> 32);
    }
    int64_t diff = (int64_t)u[j + n] - borrow;
    u[j + n] = static_cast<uint32_t>(diff & 0xFFFFFFFF);

    // D5: Store quotient digit
    quotient.limbs[j] = static_cast<uint32_t>(qhat);

    // D6: Add back (very rare — probability ≈ 2/base)
    if (diff < 0) {
      quotient.limbs[j]--;
      uint64_t carry = 0;
      for (size_t i = 0; i < n; i++) {
        uint64_t sum = (uint64_t)u[j + i] + v[i] + carry;
        u[j + i] = static_cast<uint32_t>(sum);
        carry = sum >> 32;
      }
      u[j + n] += static_cast<uint32_t>(carry);
    }
  }

  // D8: Unnormalize — shift remainder back
  remainder.limbs.resize(n, 0);
  if (shift > 0) {
    uint32_t carry = 0;
    for (int i = n - 1; i >= 0; i--) {
      uint64_t tmp = ((uint64_t)carry << 32) | u[i];
      remainder.limbs[i] = static_cast<uint32_t>(tmp >> shift);
      carry = static_cast<uint32_t>(tmp & ((1ULL << shift) - 1));
    }
  } else {
    for (size_t i = 0; i < n; i++)
      remainder.limbs[i] = u[i];
  }

  quotient.trim();
  remainder.trim();
}

BigInt BigInt::operator/(const BigInt &other) const {
  BigInt q, r;
  divideUnsigned(*this, other, q, r);
  if (!q.limbs.empty() && !(q.limbs.size() == 1 && q.limbs[0] == 0)) {
    q.negative = (negative != other.negative);
  }
  return q;
}

BigInt BigInt::operator%(const BigInt &other) const {
  BigInt q, r;
  divideUnsigned(*this, other, q, r);
  r.negative = negative; // standard mathematics convention, though we mostly
                         // use unsigned positive mod
  if (r.negative && !(r.limbs.size() == 1 && r.limbs[0] == 0)) {
    // usually in crypto positive mod is wanted
    r = r + other;
    r.negative = false;
  }
  return r;
}

// >>>*** Bitwise Operators ***<<<
BigInt BigInt::operator&(const BigInt &other) const {
  BigInt res;
  size_t n = std::max(limbs.size(), other.limbs.size());
  for (size_t i = 0; i < n; i++) {
    uint32_t v1 = (i < limbs.size() ? limbs[i] : 0);
    uint32_t v2 = (i < other.limbs.size() ? other.limbs[i] : 0);
    res.limbs.push_back(v1 & v2);
  }
  res.trim();
  return res;
}

BigInt BigInt::operator|(const BigInt &other) const {
  BigInt res;
  size_t n = std::max(limbs.size(), other.limbs.size());
  for (size_t i = 0; i < n; i++) {
    uint32_t v1 = (i < limbs.size() ? limbs[i] : 0);
    uint32_t v2 = (i < other.limbs.size() ? other.limbs[i] : 0);
    res.limbs.push_back(v1 | v2);
  }
  res.trim();
  return res;
}

BigInt BigInt::operator~() const {
  BigInt res;
  for (size_t i = 0; i < limbs.size(); i++) {
    res.limbs.push_back(~limbs[i]);
  }
  // We don't trim here usually for a mask, but to be safe:
  // If it's a mask, it will retain limbs.size()
  return res;
}