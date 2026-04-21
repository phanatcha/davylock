#include "../include/davy.hpp"
#include <iostream>
#include <string>

void print_usage() {
  std::cout
      << "DavyLock — Zero-trust file encryption tool\n"
      << "\n"
      << "Usage:\n"
      << "  davy keygen --out <dir>              Generate RSA keypair\n"
      << "  davy encrypt --pub <key> <file>      Encrypt a file\n"
      << "  davy decrypt --priv <key> <file> [--out <file>] Decrypt a "
         ".davy file\n"
      << "  davy cloud-push <bucket> <file>      Upload a .davy file to S3\n"
      << "  davy cloud-pull <bucket> <key> <out> Download a .davy file from "
         "S3\n"
      << "\n"
      << "Examples:\n"
      << "  davy keygen --out keys/\n"
      << "  davy encrypt --pub keys/pub.davy secret.txt\n"
      << "  davy decrypt --priv keys/priv.davy secret.txt.davy --out "
         "restored.txt\n"
      << "  davy cloud-push my-secure-bucket secret.txt.davy\n"
      << "  davy cloud-pull my-secure-bucket secret.txt.davy downloaded.davy\n";
}

int main(int argc, char *argv[]) {
  if (argc < 2) {
    print_usage();
    return 1;
  }

  std::string command = argv[1];
  try {
    if (command == "cloud-push") {
      if (argc < 4) {
        std::cerr
            << "Usage: davy cloud-push <bucket-name> <encrypted_file.davy>"
            << std::endl;
        return 1;
      }
      upload_to_cloud(argv[2], argv[3]);

    } else if (command == "cloud-pull") {
      if (argc < 5) {
        std::cerr << "Usage: davy cloud-pull <bucket-name> <s3_object_key> "
                     "<local_output.davy>"
                  << std::endl;
        return 1;
      }
      download_from_cloud(argv[2], argv[3], argv[4]);

    } else if (command == "keygen") {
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
        std::cerr << "Usage: davy decrypt --priv <key> <file> [--out <file>]"
                  << std::endl;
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
  } catch (const std::exception &e) {
    std::cerr << "[!] Error: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}