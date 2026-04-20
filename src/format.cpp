#include "../include/format.hpp"
#include <fstream>
#include <stdexcept>
#include <cstring>

// ── Helper: write a BigInt to a binary stream ──
// Format: [4B LE limb count] [limb data...]
static void write_bigint(std::ofstream& out, const BigInt& b)
{
    uint32_t count = static_cast<uint32_t>(b.limbs.size());
    out.write(reinterpret_cast<const char*>(&count), 4);
    if (count > 0) {
        out.write(reinterpret_cast<const char*>(b.limbs.data()), count * sizeof(uint32_t));
    }
}

// ── Helper: read a BigInt from a binary stream ──
static BigInt read_bigint(std::ifstream& in)
{
    uint32_t count = 0;
    in.read(reinterpret_cast<char*>(&count), 4);
    if (!in) throw std::runtime_error("Failed to read BigInt length");

    BigInt b;
    b.limbs.resize(count);
    if (count > 0) {
        in.read(reinterpret_cast<char*>(b.limbs.data()), count * sizeof(uint32_t));
    }
    if (!in) throw std::runtime_error("Failed to read BigInt data");
    return b;
}

// ── Key file I/O ──

void save_public_key(const std::string& path, const RSAPublicKey& pub)
{
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot open file for writing: " + path);

    out.write(KEY_MAGIC, KEY_MAGIC_LEN);
    out.write(reinterpret_cast<const char*>(&KEY_VERSION), 1);

    write_bigint(out, pub.n);
    write_bigint(out, pub.e);
}

RSAPublicKey load_public_key(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open key file: " + path);

    char magic[KEY_MAGIC_LEN];
    in.read(magic, KEY_MAGIC_LEN);
    if (std::memcmp(magic, KEY_MAGIC, KEY_MAGIC_LEN) != 0)
        throw std::runtime_error("Invalid key file magic");

    uint8_t version;
    in.read(reinterpret_cast<char*>(&version), 1);
    if (version != KEY_VERSION)
        throw std::runtime_error("Unsupported key file version");

    RSAPublicKey pub;
    pub.n = read_bigint(in);
    pub.e = read_bigint(in);
    return pub;
}

void save_private_key(const std::string& path, const RSAPrivateKey& priv)
{
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot open file for writing: " + path);

    out.write(KEY_MAGIC, KEY_MAGIC_LEN);
    out.write(reinterpret_cast<const char*>(&KEY_VERSION), 1);

    write_bigint(out, priv.n);
    write_bigint(out, priv.d);
    write_bigint(out, priv.p);
    write_bigint(out, priv.q);
}

RSAPrivateKey load_private_key(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open key file: " + path);

    char magic[KEY_MAGIC_LEN];
    in.read(magic, KEY_MAGIC_LEN);
    if (std::memcmp(magic, KEY_MAGIC, KEY_MAGIC_LEN) != 0)
        throw std::runtime_error("Invalid key file magic");

    uint8_t version;
    in.read(reinterpret_cast<char*>(&version), 1);
    if (version != KEY_VERSION)
        throw std::runtime_error("Unsupported key file version");

    RSAPrivateKey priv;
    priv.n = read_bigint(in);
    priv.d = read_bigint(in);
    priv.p = read_bigint(in);
    priv.q = read_bigint(in);
    return priv;
}

// ── Encrypted .davy file I/O ──

void write_davy_file(const std::string& path,
                     const std::vector<unsigned char>& encrypted_aes_key,
                     const unsigned char iv[12],
                     const unsigned char tag[16],
                     const std::vector<unsigned char>& ciphertext)
{
    std::ofstream out(path, std::ios::binary);
    if (!out) throw std::runtime_error("Cannot open file for writing: " + path);

    // Header
    out.write(FILE_MAGIC, FILE_MAGIC_LEN);
    out.write(reinterpret_cast<const char*>(&FILE_VERSION), 1);

    // RSA-encrypted key length (2 bytes LE)
    uint16_t key_len = static_cast<uint16_t>(encrypted_aes_key.size());
    out.write(reinterpret_cast<const char*>(&key_len), 2);

    // RSA-encrypted AES key
    out.write(reinterpret_cast<const char*>(encrypted_aes_key.data()), key_len);

    // IV (12 bytes) + GCM tag (16 bytes)
    out.write(reinterpret_cast<const char*>(iv), 12);
    out.write(reinterpret_cast<const char*>(tag), 16);

    // Ciphertext
    out.write(reinterpret_cast<const char*>(ciphertext.data()), ciphertext.size());
}

DavyFile read_davy_file(const std::string& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open .davy file: " + path);

    // Verify magic
    char magic[FILE_MAGIC_LEN];
    in.read(magic, FILE_MAGIC_LEN);
    if (std::memcmp(magic, FILE_MAGIC, FILE_MAGIC_LEN) != 0)
        throw std::runtime_error("Invalid .davy file magic");

    // Version
    uint8_t version;
    in.read(reinterpret_cast<char*>(&version), 1);
    if (version != FILE_VERSION)
        throw std::runtime_error("Unsupported .davy file version");

    // RSA-encrypted key length
    uint16_t key_len;
    in.read(reinterpret_cast<char*>(&key_len), 2);

    DavyFile df;

    // RSA-encrypted AES key
    df.encrypted_aes_key.resize(key_len);
    in.read(reinterpret_cast<char*>(df.encrypted_aes_key.data()), key_len);

    // IV + tag
    in.read(reinterpret_cast<char*>(df.iv), 12);
    in.read(reinterpret_cast<char*>(df.tag), 16);

    if (!in) throw std::runtime_error("Failed to read .davy file header");

    // Ciphertext (rest of the file)
    df.ciphertext.assign(std::istreambuf_iterator<char>(in),
                         std::istreambuf_iterator<char>());

    return df;
}
