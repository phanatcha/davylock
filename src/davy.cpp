#include "../include/davy.hpp"
#include "../include/aes.hpp"
#include "../include/format.hpp"
#include "../include/rsa.hpp"
#include <fstream>
#include <iostream>
#include <openssl/crypto.h>
#include <stdexcept>
#include <vector>

#include <filesystem>
namespace fs = std::filesystem;

void davy_keygen(const std::string &output_dir, size_t bit_len) {
  std::cout << "[*] Generating " << bit_len << "-bit RSA keypair..."
            << std::endl;

  // Ensure output directory exists
  if (!output_dir.empty()) {
    try {
      fs::create_directories(output_dir);
    } catch (const fs::filesystem_error &e) {
      throw std::runtime_error("Failed to create directory: " +
                               std::string(e.what()));
    }
  }

  RSAPublicKey pub;
  RSAPrivateKey priv;
  generate_rsa_keys(bit_len, pub, priv);

  fs::path dir(output_dir);
  std::string pub_path = (dir / "pub.davy").string();
  std::string priv_path = (dir / "priv.davy").string();

  save_public_key(pub_path, pub);
  save_private_key(priv_path, priv);

  std::cout << "[+] Public key saved to:  " << pub_path << std::endl;
  std::cout << "[+] Private key saved to: " << priv_path << std::endl;
}

void davy_encrypt(const std::string &pub_key_path,
                  const std::string &input_path) {
  // 1. Load the public key
  std::cout << "[*] Loading public key from " << pub_key_path << std::endl;
  RSAPublicKey pub = load_public_key(pub_key_path);

  // 2. Read the input file
  std::ifstream in(input_path, std::ios::binary);
  if (!in)
    throw std::runtime_error("Cannot open input file: " + input_path);

  std::vector<unsigned char> plaintext((std::istreambuf_iterator<char>(in)),
                                       std::istreambuf_iterator<char>());
  in.close();

  std::cout << "[*] Read " << plaintext.size() << " bytes from " << input_path
            << std::endl;

  // 3. Generate a fresh AES key and IV
  unsigned char aes_key[AES_KEY_SIZE];
  unsigned char iv[AES_IV_SIZE];
  generate_aes_key(aes_key);
  generate_iv(iv);

  // 4. Encrypt the file content with AES-256-GCM
  std::vector<unsigned char> ciphertext;
  unsigned char tag[AES_GCM_TAG_SIZE];
  if (!aes_gcm_encrypt(plaintext.data(), plaintext.size(), aes_key, iv,
                       ciphertext, tag)) {
    OPENSSL_cleanse(aes_key, AES_KEY_SIZE);
    throw std::runtime_error("AES-GCM encryption failed");
  }

  // 5. Encrypt the AES key with RSA-OAEP
  std::vector<unsigned char> aes_key_vec(aes_key, aes_key + AES_KEY_SIZE);
  BigInt encrypted_key_bigint = rsa_encrypt_oaep(aes_key_vec, pub);

  // Convert encrypted key BigInt to bytes
  size_t rsa_key_bytes = pub.n.limbs.size() * 4;
  std::vector<unsigned char> encrypted_key;
  bigint_to_bytes(encrypted_key_bigint, encrypted_key, rsa_key_bytes);

  // 6. Securely erase the AES key from memory
  OPENSSL_cleanse(aes_key, AES_KEY_SIZE);
  OPENSSL_cleanse(aes_key_vec.data(), aes_key_vec.size());

  // 7. Write the .davy file
  std::string output_path = input_path + ".davy";
  write_davy_file(output_path, encrypted_key, iv, tag, ciphertext);

  std::cout << "[+] Encrypted file saved to: " << output_path << std::endl;
}

void davy_decrypt(const std::string &priv_key_path,
                  const std::string &davy_path,
                  const std::string &requested_output_path) {
  // 1. Load the private key
  std::cout << "[*] Loading private key from " << priv_key_path << std::endl;
  RSAPrivateKey priv = load_private_key(priv_key_path);

  // 2. Read the .davy file
  DavyFile df = read_davy_file(davy_path);
  std::cout << "[*] Read .davy file: " << df.encrypted_aes_key.size()
            << "B encrypted key, " << df.ciphertext.size() << "B ciphertext"
            << std::endl;

  // 3. Decrypt the AES key with RSA-OAEP
  BigInt encrypted_key_bigint =
      bytes_to_bigint(df.encrypted_aes_key.data(), df.encrypted_aes_key.size());
  std::vector<unsigned char> aes_key =
      rsa_decrypt_oaep(encrypted_key_bigint, priv);

  if (aes_key.size() != AES_KEY_SIZE) {
    throw std::runtime_error("Decrypted AES key has wrong size: " +
                             std::to_string(aes_key.size()) + " (expected 32)");
  }

  // 4. Decrypt the file content with AES-256-GCM
  std::vector<unsigned char> plaintext;
  if (!aes_gcm_decrypt(df.ciphertext.data(), df.ciphertext.size(),
                       aes_key.data(), df.iv, df.tag, plaintext)) {
    OPENSSL_cleanse(aes_key.data(), aes_key.size());
    throw std::runtime_error(
        "AES-GCM decryption failed — file may be corrupted or tampered");
  }

  // 5. Securely erase the AES key
  OPENSSL_cleanse(aes_key.data(), aes_key.size());

  // 6. Determine output path
  std::string output_path = requested_output_path;
  if (output_path.empty()) {
    // Default: append .decrypted to distinguish from the original
    output_path = davy_path;
    if (output_path.size() > 5 &&
        output_path.substr(output_path.size() - 5) == ".davy") {
      output_path =
          output_path.substr(0, output_path.size() - 5) + ".decrypted";
    } else {
      output_path += ".decrypted";
    }
  }

  std::ofstream out(output_path, std::ios::binary);
  if (!out)
    throw std::runtime_error("Cannot write output file: " + output_path);
  out.write(reinterpret_cast<const char *>(plaintext.data()), plaintext.size());
  out.close();

  std::cout << "[+] Decrypted file saved to: " << output_path << std::endl;
}
