cmake_minimum_required(VERSION 3.12)
project(zkp-auth-system)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")

# Find required packages
find_package(PkgConfig REQUIRED)
pkg_check_modules(CRYPTOPP REQUIRED libcrypto++)
pkg_check_modules(SQLITE3 REQUIRED sqlite3)

# Include directories
include_directories(${CRYPTOPP_INCLUDE_DIRS})
include_directories(${SQLITE3_INCLUDE_DIRS})
include_directories(${CMAKE_SOURCE_DIR}/third_party)

# ZKP Authentication Library
add_library(zkp_auth_lib
    src/zkp/chaum_pedersen.cpp
    src/db/user_database.cpp
)

target_link_libraries(zkp_auth_lib
    ${CRYPTOPP_LIBRARIES}
    ${SQLITE3_LIBRARIES}
    pthread
)

# Authentication Server Executable
add_executable(auth_server
    src/server/auth_server.cpp
    src/server/main.cpp
)

target_link_libraries(auth_server
    zkp_auth_lib
    ${CRYPTOPP_LIBRARIES}
    ${SQLITE3_LIBRARIES}
    pthread
)

# CLI Client Executable
add_executable(auth_client
    src/client/cli_client.cpp
)

target_link_libraries(auth_client
    pthread
)

# Testing
enable_testing()
find_package(Catch2 QUIET)

if(Catch2_FOUND)
    add_executable(test_zkp
        tests/test_zkp.cpp
        tests/test_zkp_unit.cpp
    )

    target_link_libraries(test_zkp
        zkp_auth_lib
        Catch2::Catch2
        ${CRYPTOPP_LIBRARIES}
        ${SQLITE3_LIBRARIES}
        pthread
    )

    add_test(NAME test_zkp COMMAND test_zkp)
endif()
