#include "../include/aes.hpp"
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/crypto.h>
#include <stdexcept>
#include <cstring>

void generate_aes_key(unsigned char key[AES_KEY_SIZE])
{
    if (RAND_bytes(key, AES_KEY_SIZE) != 1) {
        throw std::runtime_error("Failed to generate AES key via RAND_bytes");
    }
}

void generate_iv(unsigned char iv[AES_IV_SIZE])
{
    if (RAND_bytes(iv, AES_IV_SIZE) != 1) {
        throw std::runtime_error("Failed to generate IV via RAND_bytes");
    }
}

bool aes_gcm_encrypt(
    const unsigned char* plaintext, size_t plaintext_len,
    const unsigned char key[AES_KEY_SIZE],
    const unsigned char iv[AES_IV_SIZE],
    std::vector<unsigned char>& ciphertext,
    unsigned char tag[AES_GCM_TAG_SIZE])
{
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return false;

    bool success = false;
    int len = 0;
    int ciphertext_len = 0;

    // Allocate output buffer (same size as plaintext for GCM)
    ciphertext.resize(plaintext_len);

    do {
        // Initialize encryption with AES-256-GCM
        if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1)
            break;

        // Set IV length (96 bits is the recommended size for GCM)
        if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, AES_IV_SIZE, NULL) != 1)
            break;

        // Set key and IV
        if (EVP_EncryptInit_ex(ctx, NULL, NULL, key, iv) != 1)
            break;

        // Encrypt the plaintext
        if (plaintext_len > 0) {
            if (EVP_EncryptUpdate(ctx, ciphertext.data(), &len, plaintext, plaintext_len) != 1)
                break;
            ciphertext_len = len;
        }

        // Finalize encryption
        if (EVP_EncryptFinal_ex(ctx, ciphertext.data() + ciphertext_len, &len) != 1)
            break;
        ciphertext_len += len;

        // Get the GCM authentication tag
        if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, AES_GCM_TAG_SIZE, tag) != 1)
            break;

        ciphertext.resize(ciphertext_len);
        success = true;
    } while (false);

    EVP_CIPHER_CTX_free(ctx);
    return success;
}

bool aes_gcm_decrypt(
    const unsigned char* ciphertext, size_t ciphertext_len,
    const unsigned char key[AES_KEY_SIZE],
    const unsigned char iv[AES_IV_SIZE],
    const unsigned char tag[AES_GCM_TAG_SIZE],
    std::vector<unsigned char>& plaintext)
{
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return false;

    bool success = false;
    int len = 0;
    int plaintext_len = 0;

    // Allocate output buffer
    plaintext.resize(ciphertext_len);

    do {
        // Initialize decryption with AES-256-GCM
        if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, NULL, NULL) != 1)
            break;

        // Set IV length
        if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_IVLEN, AES_IV_SIZE, NULL) != 1)
            break;

        // Set key and IV
        if (EVP_DecryptInit_ex(ctx, NULL, NULL, key, iv) != 1)
            break;

        // Decrypt the ciphertext
        if (ciphertext_len > 0) {
            if (EVP_DecryptUpdate(ctx, plaintext.data(), &len, ciphertext, ciphertext_len) != 1)
                break;
            plaintext_len = len;
        }

        // Set the expected GCM authentication tag before finalization
        if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, AES_GCM_TAG_SIZE,
                                const_cast<unsigned char*>(tag)) != 1)
            break;

        // Finalize decryption — this verifies the authentication tag
        // Returns 0 if the tag doesn't match (tampered data)
        int ret = EVP_DecryptFinal_ex(ctx, plaintext.data() + plaintext_len, &len);
        if (ret <= 0) {
            // Authentication failed — ciphertext was tampered with
            OPENSSL_cleanse(plaintext.data(), plaintext.size());
            plaintext.clear();
            break;
        }
        plaintext_len += len;

        plaintext.resize(plaintext_len);
        success = true;
    } while (false);

    EVP_CIPHER_CTX_free(ctx);
    return success;
}
