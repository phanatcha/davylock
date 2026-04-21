#ifndef DAVY_HPP
#define DAVY_HPP

#include <string>

// Generate an RSA keypair and save to output_dir/pub.davy and
// output_dir/priv.davy
void davy_keygen(const std::string &output_dir, size_t bit_len = 1024);

// Encrypt a file using a public key, producing input_path + ".davy"
void davy_encrypt(const std::string &pub_key_path,
                  const std::string &input_path);

// Decrypt a .davy file using a private key
void davy_decrypt(const std::string &priv_key_path,
                  const std::string &davy_path,
                  const std::string &output_path = "");

// Cloud Integration
void upload_to_cloud(const std::string &bucket, const std::string &filepath);
void download_from_cloud(const std::string &bucket,
                         const std::string &object_key,
                         const std::string &output_path);

#endif
