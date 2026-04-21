#include "../include/davy.hpp"
#include <aws/core/Aws.h>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/GetObjectRequest.h>
#include <aws/s3/model/PutObjectRequest.h>
#include <fstream>
#include <iostream>

/**
 * Uploads a local encrypted .davy file to a specified S3 bucket.
 * Uses the AWS SDK for C++ to handle the network transfer.
 */
void upload_to_cloud(const std::string &bucket, const std::string &filepath) {
  // Initialize the AWS SDK API
  Aws::SDKOptions options;
  Aws::InitAPI(options);

  {
    // Define the S3 Client
    Aws::S3::S3Client s3_client;

    // Set up the PutObject request
    Aws::S3::Model::PutObjectRequest request;
    request.SetBucket(bucket);

    // Use the local filename as the S3 Key (object name)
    request.SetKey(filepath);

    // Open the encrypted .davy file as a binary stream
    auto data = Aws::MakeShared<Aws::FStream>(
        "DavyTag", filepath.c_str(), std::ios_base::in | std::ios_base::binary);

    if (!*data) {
      std::cerr << "Error: Could not open file for upload: " << filepath
                << std::endl;
      Aws::ShutdownAPI(options);
      return;
    }

    request.SetBody(data);

    // Execute the upload
    auto outcome = s3_client.PutObject(request);

    if (outcome.IsSuccess()) {
      std::cout << "Successfully uploaded encrypted vault [" << filepath
                << "] to S3 bucket [" << bucket << "]." << std::endl;
    } else {
      std::cerr << "Cloud Upload Failed: " << outcome.GetError().GetMessage()
                << std::endl;
    }
  }

  // Properly shut down the SDK to release memory and network resources
  Aws::ShutdownAPI(options);
}

/**
 * Downloads an encrypted .davy file from a specified S3 bucket.
 * Uses the AWS SDK for C++ to handle the network transfer.
 */
void download_from_cloud(const std::string &bucket,
                         const std::string &object_key,
                         const std::string &output_path) {
  Aws::SDKOptions options;
  Aws::InitAPI(options);

  {
    Aws::S3::S3Client s3_client;

    Aws::S3::Model::GetObjectRequest request;
    request.SetBucket(bucket);
    request.SetKey(object_key);

    auto outcome = s3_client.GetObject(request);

    if (outcome.IsSuccess()) {
      auto &retrieved_file = outcome.GetResult().GetBody();
      Aws::OFStream local_file(output_path.c_str(),
                               std::ios_base::out | std::ios_base::binary);
      local_file << retrieved_file.rdbuf();

      if (local_file.good()) {
        std::cout << "Successfully downloaded encrypted vault [" << object_key
                  << "] from S3 bucket [" << bucket << "] to [" << output_path
                  << "]." << std::endl;
      } else {
        std::cerr << "Error writing downloaded file to [" << output_path << "]."
                  << std::endl;
      }
    } else {
      std::cerr << "Cloud Download Failed: " << outcome.GetError().GetMessage()
                << std::endl;
    }
  }

  Aws::ShutdownAPI(options);
}