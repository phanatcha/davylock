#include "../include/bigint.hpp"
#include "../include/modmath.hpp"
#include "../include/prime.hpp"
#include "../include/rsa.hpp"
#include <cassert>
#include <iostream>
#include <vector>

void test_eea();
void test_rsa_raw_roundtrip();

int main() {
  test_eea();
  test_rsa_raw_roundtrip();
  std::cout << "All RSA operations tests passed." << std::endl;
  return 0;
}

void test_eea() {
  // Test with known small RSA values
  // p=61, q=53 -> phi = 60*52 = 3120, e=17
  BigInt e_small(17);
  BigInt p(61);
  BigInt q(53);
  BigInt phi = (p - BigInt(1)) * (q - BigInt(1)); // 3120

  BigInt d = extended_euclidean(e_small, phi);

  // Verify: e * d mod phi == 1
  BigInt ed = e_small * d;
  BigInt rem = ed % phi;
  assert(rem == BigInt(1));

  // Also verify with e=65537 and a larger phi
  BigInt p2(7919); // known prime
  BigInt q2(7907); // known prime
  BigInt phi2 = (p2 - BigInt(1)) * (q2 - BigInt(1));
  BigInt e2(65537);
  BigInt d2 = extended_euclidean(e2, phi2);
  BigInt ed2 = e2 * d2;
  assert((ed2 % phi2) == BigInt(1));

  std::cout << "EEA evaluation passed!" << std::endl;
}

void test_rsa_raw_roundtrip() {
  // Use a 256-bit key for speed (two 128-bit primes)
  RSAPublicKey pub;
  RSAPrivateKey priv;
  generate_rsa_keys(256, pub, priv);

  // Verify key math: e * d mod phi == 1
  BigInt phi = (priv.p - BigInt(1)) * (priv.q - BigInt(1));
  BigInt prod = pub.e * priv.d;
  assert((prod % phi) == BigInt(1));
  std::cout << "Key generation math verified!" << std::endl;

  // Raw RSA roundtrip (no OAEP, just modular_pow for correctness)
  // Encrypt a small message m < n
  BigInt message(42);
  BigInt ciphertext = modular_pow(message, pub.e, pub.n);
  BigInt decrypted = modular_pow(ciphertext, priv.d, priv.n);
  assert(decrypted == message);

  // Test with a larger message
  BigInt message2(123456789);
  BigInt ciphertext2 = modular_pow(message2, pub.e, pub.n);
  BigInt decrypted2 = modular_pow(ciphertext2, priv.d, priv.n);
  assert(decrypted2 == message2);

  std::cout << "Raw RSA roundtrip passed!" << std::endl;

  // OAEP roundtrip with 1024-bit key (now feasible thanks to Knuth Algorithm D)
  RSAPublicKey pub1024;
  RSAPrivateKey priv1024;
  std::cout << "Generating 1024-bit RSA keypair for OAEP test..." << std::endl;
  generate_rsa_keys(1024, pub1024, priv1024);
  std::cout << "Keypair generated!" << std::endl;

  // Mock a 32-byte AES key
  std::vector<unsigned char> aes_key = {
      0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,
      0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16,
      0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20};

  BigInt ct = rsa_encrypt_oaep(aes_key, pub1024);
  std::vector<unsigned char> recovered = rsa_decrypt_oaep(ct, priv1024);

  assert(recovered.size() == aes_key.size());
  for (size_t i = 0; i < aes_key.size(); i++) {
    assert(recovered[i] == aes_key[i]);
  }
  std::cout << "OAEP roundtrip with 1024-bit key passed!" << std::endl;
}
