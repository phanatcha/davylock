#ifndef AES_HPP
#define AES_HPP

#include <cstdint>
#include <vector>

// AES-256-GCM key size (32 bytes) and IV size (12 bytes)
constexpr size_t AES_KEY_SIZE = 32;
constexpr size_t AES_IV_SIZE = 12;
constexpr size_t AES_GCM_TAG_SIZE = 16;

// Generates a cryptographically secure random 256-bit AES key
void generate_aes_key(unsigned char key[AES_KEY_SIZE]);

// Generates a cryptographically secure random 96-bit IV
void generate_iv(unsigned char iv[AES_IV_SIZE]);

// Encrypts plaintext using AES-256-GCM.
// Returns true on success. Ciphertext and tag are written to the output
// parameters.
bool aes_gcm_encrypt(const unsigned char *plaintext, size_t plaintext_len,
                     const unsigned char key[AES_KEY_SIZE],
                     const unsigned char iv[AES_IV_SIZE],
                     std::vector<unsigned char> &ciphertext,
                     unsigned char tag[AES_GCM_TAG_SIZE]);

// Decrypts ciphertext using AES-256-GCM with authentication verification.
// Returns true on success, false if the authentication tag does not match
// (tampered data).
bool aes_gcm_decrypt(const unsigned char *ciphertext, size_t ciphertext_len,
                     const unsigned char key[AES_KEY_SIZE],
                     const unsigned char iv[AES_IV_SIZE],
                     const unsigned char tag[AES_GCM_TAG_SIZE],
                     std::vector<unsigned char> &plaintext);

#endif
