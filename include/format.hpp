#ifndef FORMAT_HPP
#define FORMAT_HPP

#include "rsa.hpp"
#include "bigint.hpp"
#include <string>
#include <vector>
#include <cstdint>

// Magic bytes for key files and encrypted files
constexpr char KEY_MAGIC[] = "DAVYK";
constexpr size_t KEY_MAGIC_LEN = 5;
constexpr uint8_t KEY_VERSION = 0x01;

constexpr char FILE_MAGIC[] = "DAVY";
constexpr size_t FILE_MAGIC_LEN = 4;
constexpr uint8_t FILE_VERSION = 0x01;

// ── Key file I/O ──

// Saves an RSA public key to a binary file
void save_public_key(const std::string& path, const RSAPublicKey& pub);

// Loads an RSA public key from a binary file
RSAPublicKey load_public_key(const std::string& path);

// Saves an RSA private key to a binary file
void save_private_key(const std::string& path, const RSAPrivateKey& priv);

// Loads an RSA private key from a binary file
RSAPrivateKey load_private_key(const std::string& path);

// ── Encrypted .davy file I/O ──

struct DavyFile {
    std::vector<unsigned char> encrypted_aes_key;
    unsigned char iv[12];
    unsigned char tag[16];
    std::vector<unsigned char> ciphertext;
};

// Writes a .davy encrypted file
void write_davy_file(const std::string& path,
                     const std::vector<unsigned char>& encrypted_aes_key,
                     const unsigned char iv[12],
                     const unsigned char tag[16],
                     const std::vector<unsigned char>& ciphertext);

// Reads a .davy encrypted file
DavyFile read_davy_file(const std::string& path);

#endif
