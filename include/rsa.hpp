#ifndef RSA_HPP
#define RSA_HPP

#include "bigint.hpp"
#include <vector>

struct RSAPublicKey {
  BigInt n;
  BigInt e;
};

struct RSAPrivateKey {
  BigInt n;
  BigInt d;
  BigInt p;
  BigInt q;
};

// Generates an RSA keypair roughly given the modular bit limits (e.g., 2048)
void generate_rsa_keys(size_t bit_len, RSAPublicKey &pub, RSAPrivateKey &priv);

// Extended Euclidean Algorithm: Find x such that a*x = 1 (mod b)
BigInt extended_euclidean(const BigInt &a, const BigInt &b);

// Converts an arbitrary byte-buffer to a BigInt internally using OpenSSL OAEP
// mapping limits
BigInt rsa_encrypt_oaep(const std::vector<unsigned char> &message,
                        const RSAPublicKey &pub);

// Recovers arbitrary byte buffers natively reversing the modulo math into
// OpenSSL un-padding limits
std::vector<unsigned char> rsa_decrypt_oaep(const BigInt &ciphertext,
                                            const RSAPrivateKey &priv);

// Helper conversions for buffer mappings
BigInt bytes_to_bigint(const unsigned char *buffer, size_t len);
void bigint_to_bytes(const BigInt &b, std::vector<unsigned char> &buffer,
                     size_t target_len);

#endif
