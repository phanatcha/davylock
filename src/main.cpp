#include "../include/davy.hpp"
#include <iostream>
#include <string>

void print_usage()
{
    std::cout << "DavyLock — Zero-trust file encryption tool\n"
              << "\n"
              << "Usage:\n"
              << "  davy keygen --out <dir>              Generate RSA keypair\n"
              << "  davy encrypt --pub <key> <file>      Encrypt a file\n"
              << "  davy decrypt --priv <key> <file> [--out <file>] Decrypt a .davy file\n"
              << "\n"
              << "Examples:\n"
              << "  davy keygen --out keys/\n"
              << "  davy encrypt --pub keys/pub.davy secret.txt\n"
              << "  davy decrypt --priv keys/priv.davy secret.txt.davy --out restored.txt\n";
}

int main(int argc, char* argv[])
{
    if (argc < 2) {
        print_usage();
        return 1;
    }

    std::string command = argv[1];

    try {
        if (command == "keygen") {
            if (argc < 4 || std::string(argv[2]) != "--out") {
                std::cerr << "Usage: davy keygen --out <dir>" << std::endl;
                return 1;
            }
            davy_keygen(argv[3]);

        } else if (command == "encrypt") {
            if (argc < 5 || std::string(argv[2]) != "--pub") {
                std::cerr << "Usage: davy encrypt --pub <key> <file>" << std::endl;
                return 1;
            }
            davy_encrypt(argv[3], argv[4]);

        } else if (command == "decrypt") {
            if (argc < 5 || std::string(argv[2]) != "--priv") {
                std::cerr << "Usage: davy decrypt --priv <key> <file> [--out <file>]" << std::endl;
                return 1;
            }
            
            std::string output_path = "";
            if (argc >= 7 && std::string(argv[5]) == "--out") {
                output_path = argv[6];
            }
            davy_decrypt(argv[3], argv[4], output_path);

        } else {
            std::cerr << "Unknown command: " << command << std::endl;
            print_usage();
            return 1;
        }
    } catch (const std::exception& e) {
        std::cerr << "[!] Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}