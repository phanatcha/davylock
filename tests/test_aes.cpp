#include "../include/aes.hpp"
#include <cassert>
#include <iostream>
#include <cstring>

void test_roundtrip();
void test_tamper_detection();
void test_empty_plaintext();

int main()
{
    test_roundtrip();
    test_tamper_detection();
    test_empty_plaintext();
    std::cout << "All AES-256-GCM tests passed." << std::endl;
    return 0;
}

void test_roundtrip()
{
    // Generate key and IV
    unsigned char key[AES_KEY_SIZE];
    unsigned char iv[AES_IV_SIZE];
    generate_aes_key(key);
    generate_iv(iv);

    // Test message
    const char* message = "Hello, DavyLock! This is a secret file content.";
    size_t msg_len = strlen(message);

    // Encrypt
    std::vector<unsigned char> ciphertext;
    unsigned char tag[AES_GCM_TAG_SIZE];
    bool enc_ok = aes_gcm_encrypt(
        reinterpret_cast<const unsigned char*>(message), msg_len,
        key, iv, ciphertext, tag
    );
    assert(enc_ok);

    // Ciphertext should be the same length as plaintext (GCM is a stream mode)
    assert(ciphertext.size() == msg_len);

    // Ciphertext should not equal plaintext
    assert(memcmp(ciphertext.data(), message, msg_len) != 0);

    // Decrypt
    std::vector<unsigned char> recovered;
    bool dec_ok = aes_gcm_decrypt(
        ciphertext.data(), ciphertext.size(),
        key, iv, tag, recovered
    );
    assert(dec_ok);

    // Verify byte equality
    assert(recovered.size() == msg_len);
    assert(memcmp(recovered.data(), message, msg_len) == 0);

    std::cout << "Roundtrip test passed!" << std::endl;
}

void test_tamper_detection()
{
    unsigned char key[AES_KEY_SIZE];
    unsigned char iv[AES_IV_SIZE];
    generate_aes_key(key);
    generate_iv(iv);

    const char* message = "Sensitive data that must not be altered.";
    size_t msg_len = strlen(message);

    std::vector<unsigned char> ciphertext;
    unsigned char tag[AES_GCM_TAG_SIZE];
    bool enc_ok = aes_gcm_encrypt(
        reinterpret_cast<const unsigned char*>(message), msg_len,
        key, iv, ciphertext, tag
    );
    assert(enc_ok);

    // Flip one byte in the ciphertext
    ciphertext[0] ^= 0xFF;

    // Decryption should fail (authentication tag won't match)
    std::vector<unsigned char> recovered;
    bool dec_ok = aes_gcm_decrypt(
        ciphertext.data(), ciphertext.size(),
        key, iv, tag, recovered
    );
    assert(!dec_ok);
    assert(recovered.empty());

    // Also test flipping a byte in the tag
    ciphertext[0] ^= 0xFF; // restore ciphertext
    unsigned char bad_tag[AES_GCM_TAG_SIZE];
    memcpy(bad_tag, tag, AES_GCM_TAG_SIZE);
    bad_tag[0] ^= 0x01;

    dec_ok = aes_gcm_decrypt(
        ciphertext.data(), ciphertext.size(),
        key, iv, bad_tag, recovered
    );
    assert(!dec_ok);
    assert(recovered.empty());

    std::cout << "Tamper detection test passed!" << std::endl;
}

void test_empty_plaintext()
{
    unsigned char key[AES_KEY_SIZE];
    unsigned char iv[AES_IV_SIZE];
    generate_aes_key(key);
    generate_iv(iv);

    // Empty plaintext
    std::vector<unsigned char> ciphertext;
    unsigned char tag[AES_GCM_TAG_SIZE];
    bool enc_ok = aes_gcm_encrypt(nullptr, 0, key, iv, ciphertext, tag);
    assert(enc_ok);
    assert(ciphertext.empty());

    // Decrypt empty ciphertext
    std::vector<unsigned char> recovered;
    bool dec_ok = aes_gcm_decrypt(nullptr, 0, key, iv, tag, recovered);
    assert(dec_ok);
    assert(recovered.empty());

    std::cout << "Empty plaintext test passed!" << std::endl;
}
