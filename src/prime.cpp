#include "../include/prime.hpp"
#include "../include/modmath.hpp"
#include <openssl/rand.h>
#include <stdexcept>

BigInt generate_random_bigint(size_t bit_length, bool force_odd,
                              bool force_msb) {
  if (bit_length == 0)
    return BigInt(0);

  size_t byte_length = (bit_length + 7) / 8;
  std::vector<unsigned char> buffer(byte_length);

  if (RAND_bytes(buffer.data(), byte_length) != 1) {
    throw std::runtime_error("OpenSSL RAND_bytes failed");
  }

  if (force_msb) {
    buffer[0] |= 0xC0; // Ensures top two bits are 1
  }
  if (force_odd) {
    buffer[byte_length - 1] |= 0x01; // Ensures the number is odd
  }

  // Mask the topmost bits to fit the exact bit_length if it's not a multiple of
  // 8
  size_t overflow_bits = (byte_length * 8) - bit_length;
  if (overflow_bits > 0) {
    buffer[0] &= (0xFF >> overflow_bits);
    // We must re-force msb conditionally if the mask removed it,
    // though typically `force_msb` is used when length is exactly 8 bound (e.g.
    // 1024 or 2048)
    if (force_msb) {
      unsigned char msb_mask = (3 << (7 - overflow_bits - 1));
      buffer[0] |= msb_mask;
    }
  }

  BigInt res;
  res.limbs.assign((byte_length + 3) / 4, 0);
  // Parse Big-endian buffer to Little-endian limbs
  for (size_t i = 0; i < byte_length; i++) {
    size_t limb_idx = (byte_length - 1 - i) / 4;
    size_t byte_idx = (byte_length - 1 - i) % 4;
    res.limbs[limb_idx] |= (static_cast<uint32_t>(buffer[i]) << (byte_idx * 8));
  }
  res.trim();
  return res;
}

bool miller_rabin(const BigInt &n, int k) {
  if (n.limbs.empty() || (n.limbs.size() == 1 && n.limbs[0] <= 1))
    return false;
  if (n == BigInt(2) || n == BigInt(3))
    return true;
  if ((n.limbs[0] & 1) == 0)
    return false;

  BigInt n_minus_1 = n - BigInt(1);
  BigInt n_minus_3 = n - BigInt(3);

  // Factor n-1 into d * 2^r
  BigInt d = n_minus_1;
  int r = 0;
  while (!d.limbs.empty() && (d.limbs[0] & 1) == 0) {
    d = d >> 1;
    r++;
  }

  for (int i = 0; i < k; i++) {
    // Generate random witness a in [2, n-2]
    size_t byte_len = n_minus_1.limbs.size() * 4;
    BigInt a;
    std::vector<unsigned char> buf(byte_len);
    if (RAND_bytes(buf.data(), byte_len) != 1) {
      throw std::runtime_error("OpenSSL RAND_bytes failed");
    }

    a.limbs.assign((byte_len + 3) / 4, 0);
    for (size_t b = 0; b < byte_len; b++) {
      size_t l_idx = (byte_len - 1 - b) / 4;
      size_t b_idx = (byte_len - 1 - b) % 4;
      a.limbs[l_idx] |= (static_cast<uint32_t>(buf[b]) << (b_idx * 8));
    }
    a.trim();

    if (n_minus_3 > BigInt(0)) {
      a = a % n_minus_3;
    }
    a = a + BigInt(2);

    // Execute Miller-Rabin core logic
    BigInt x = modular_pow(a, d, n);

    if (x == BigInt(1) || x == n_minus_1) {
      continue;
    }

    bool pass = false;
    for (int j = 0; j < r - 1; j++) {
      x = modular_pow(x, BigInt(2), n);
      if (x == n_minus_1) {
        pass = true;
        break;
      }
    }

    if (!pass)
      return false; // Composite
  }

  return true; // Probably prime
}

BigInt generate_random_prime(size_t bit_length) {
  // Small primes for trial division sieve — eliminates ~85% of candidates
  // with very cheap single-limb modulo (fast path in Knuth Algorithm D)
  static const uint32_t small_primes[] = {
      2,   3,   5,   7,   11,  13,  17,  19,  23,  29,  31,  37,  41,  43,
      47,  53,  59,  61,  67,  71,  73,  79,  83,  89,  97,  101, 103, 107,
      109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173, 179, 181,
      191, 193, 197, 199, 211, 223, 227, 229, 233, 239, 241, 251, 257, 263,
      269, 271, 277, 281, 283, 293, 307, 311, 313, 317, 331, 337, 347, 349,
      353, 359, 367, 373, 379, 383, 389, 397, 401, 409, 419, 421, 431, 433,
      439, 443, 449, 457, 461, 463, 467, 479, 487, 491, 499, 503, 509, 521,
      541, 547, 557, 563, 569, 571, 577, 587, 593, 599, 601, 607, 613, 617,
      619, 631, 641, 643, 647, 653, 659, 661, 673, 677, 683, 691, 701, 709,
      719, 727, 733, 739, 743, 751, 757, 761, 769, 773, 787, 797};
  static const size_t num_small_primes =
      sizeof(small_primes) / sizeof(small_primes[0]);

  while (true) {
    BigInt candidate = generate_random_bigint(bit_length, true, true);

    // Trial division: skip candidates divisible by small primes
    bool divisible = false;
    for (size_t i = 0; i < num_small_primes; i++) {
      BigInt sp(small_primes[i]);
      if (candidate == sp)
        break; // candidate IS this small prime
      BigInt rem = candidate % sp;
      if (rem == BigInt(0)) {
        divisible = true;
        break;
      }
    }
    if (divisible)
      continue;

    // Candidate passed sieve — run Miller-Rabin
    if (miller_rabin(candidate, 40)) {
      return candidate;
    }
  }
}
