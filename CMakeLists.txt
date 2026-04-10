cmake_minimum_required(VERSION 3.10)
project(DavyLock VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 1. Find OpenSSL
find_package(OpenSSL REQUIRED)

# 2. Include Directories
# Since CMakeLists.txt is in the root, 'include' is just a subdirectory
include_directories(include)

# 3. Source Files
# Comment out files until you have actual content in them to avoid build errors
set(DAVY_LIB_SOURCES
    src/bigint.cpp
    # src/modexp.cpp
    # src/prime.cpp
    # src/rsa.cpp
    # src/aes.cpp
    # src/format.cpp
)

# 4. BigInt Test Executable
# This links the test and the bigint implementation
add_executable(test_bigint 
    tests/test_bigint.cpp 
    src/bigint.cpp
)

# 5. Main Project Executable
# Only enabled if main.cpp exists and is not empty
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp")
    add_executable(davy ${DAVY_LIB_SOURCES} src/main.cpp)
    target_link_libraries(davy PRIVATE OpenSSL::SSL OpenSSL::Crypto)
endif()

# 6. Ensure keys directory exists
file(MAKE_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/keys)