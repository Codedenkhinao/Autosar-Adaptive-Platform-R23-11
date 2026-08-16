cmake_minimum_required(VERSION 3.12)
project(sample_vsm VERSION 1.0.0 LANGUAGES CXX)

include(AUTOSAR/apd)

find_package(PkgConfig REQUIRED)

find_package(Threads)
find_package(Boost 1.60.0 REQUIRED COMPONENTS system filesystem thread program_options)
find_package(Poco COMPONENTS Foundation Zip REQUIRED)

# ara::com API
find_package(ara-log REQUIRED)
find_package(ara-com REQUIRED)
find_package(ara-core REQUIRED)

# ara::exec API
find_package(ara-exec-execution-client REQUIRED)

# ara::per API
find_package(ara-per REQUIRED)
find_package(apd-manifestreader REQUIRED)
find_package(ara-ucm-libs REQUIRED)


include(GNUInstallDirs)

add_definitions(-DHAS_VSOMEIP_BINDING)

# block size for TransferStart method
add_definitions(-DUCM_DATA_BLOCK_SIZE=4096)

add_subdirectory(src)
