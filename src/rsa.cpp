#include "../include/rsa.hpp"
#include "../include/modmath.hpp"
#include "../include/prime.hpp"
#include <openssl/crypto.h>
#include <openssl/rand.h>
#include <openssl/rsa.h>
#include <stdexcept>

BigInt bytes_to_bigint(const unsigned char *buffer, size_t len) {
  BigInt res;
  res.limbs.assign((len + 3) / 4, 0);
  for (size_t i = 0; i < len; i++) {
    size_t limb_idx = (len - 1 - i) / 4;
    size_t byte_idx = (len - 1 - i) % 4;
    res.limbs[limb_idx] |= (static_cast<uint32_t>(buffer[i]) << (byte_idx * 8));
  }
  res.trim();
  return res;
}

void bigint_to_bytes(const BigInt &b, std::vector<unsigned char> &buffer,
                     size_t target_len) {
  buffer.assign(target_len, 0);
  for (size_t i = 0; i < target_len; i++) {
    size_t limb_idx = (target_len - 1 - i) / 4;
    size_t byte_idx = (target_len - 1 - i) % 4;

    if (limb_idx < b.limbs.size()) {
      buffer[i] = (b.limbs[limb_idx] >> (byte_idx * 8)) & 0xFF;
    } else {
      buffer[i] = 0; // Padding leading zeros
    }
  }
}

BigInt extended_euclidean(const BigInt &a, const BigInt &b) {
  BigInt t(0), newt(1);
  BigInt r = b, newr = a;

  while (!(newr == BigInt(0))) {
    BigInt quotient = r / newr;

    BigInt temp_t = t;
    t = newt;
    BigInt prod_t = quotient * newt;
    newt = temp_t - prod_t;

    BigInt temp_r = r;
    r = newr;
    BigInt prod_r = quotient * newr;
    newr = temp_r - prod_r;
  }

  if (r > BigInt(1)) {
    throw std::runtime_error("a is not coprime to b during EEA");
  }

  if (t.negative) {
    BigInt multiple = (t / b) + BigInt(1);
    if ((t % b) == BigInt(0)) {
      multiple = t / b;
    }
    t = t + (multiple * b);
    if (t.negative) {
      t = t + b;
    }
  }
  t = t % b;
  return t;
}

void generate_rsa_keys(size_t bit_len, RSAPublicKey &pub, RSAPrivateKey &priv) {
  size_t prime_len = bit_len / 2;
  pub.e = BigInt(65537);

  // Limit for modulus factor differences: 2^(bit_len / 2 - 100)
  BigInt min_diff = BigInt(1) << (prime_len - 100);

  do {
    priv.p = generate_random_prime(prime_len);
    priv.q = generate_random_prime(prime_len);

    BigInt diff = (priv.p > priv.q) ? (priv.p - priv.q) : (priv.q - priv.p);
    if (diff > min_diff) {
      break;
    }
  } while (true);

  pub.n = priv.p * priv.q;
  priv.n = pub.n;

  BigInt p_minus_1 = priv.p - BigInt(1);
  BigInt q_minus_1 = priv.q - BigInt(1);
  BigInt phi = p_minus_1 * q_minus_1;

  priv.d = extended_euclidean(pub.e, phi);

  // Secure component cleansing according to specifications
  OPENSSL_cleanse(phi.limbs.data(), phi.limbs.size() * sizeof(uint32_t));
  OPENSSL_cleanse(p_minus_1.limbs.data(),
                  p_minus_1.limbs.size() * sizeof(uint32_t));
  OPENSSL_cleanse(q_minus_1.limbs.data(),
                  q_minus_1.limbs.size() * sizeof(uint32_t));
}

BigInt rsa_encrypt_oaep(const std::vector<unsigned char> &message,
                        const RSAPublicKey &pub) {
  // Determine byte capacity of n
  size_t k = pub.n.limbs.size() * 4;
  std::vector<unsigned char> padded(k, 0);

  if (RSA_padding_add_PKCS1_OAEP(padded.data(), k, message.data(),
                                 message.size(), NULL, 0) != 1) {
    throw std::runtime_error("OAEP padding addition failed");
  }

  BigInt padded_bigint = bytes_to_bigint(padded.data(), k);
  BigInt ciphertext = modular_pow(padded_bigint, pub.e, pub.n);

  OPENSSL_cleanse(padded.data(), k);
  return ciphertext;
}

std::vector<unsigned char> rsa_decrypt_oaep(const BigInt &ciphertext,
                                            const RSAPrivateKey &priv) {
  BigInt padded_bigint = modular_pow(ciphertext, priv.d, priv.n);

  size_t k = priv.n.limbs.size() * 4;
  std::vector<unsigned char> padded(k, 0);
  bigint_to_bytes(padded_bigint, padded, k);

  std::vector<unsigned char> out(k, 0);
  int out_len =
      RSA_padding_check_PKCS1_OAEP(out.data(), k, padded.data(), k, k, NULL, 0);
  if (out_len < 0) {
    OPENSSL_cleanse(padded.data(), k);
    throw std::runtime_error("OAEP decryption padding verification failed");
  }

  out.resize(out_len);
  OPENSSL_cleanse(padded.data(), k);
  return out;
}
