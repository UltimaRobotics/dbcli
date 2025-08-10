
cmake_minimum_required(VERSION 3.20)
project(DatabaseCLI VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include FetchContent module
include(FetchContent)

# Set static linking preferences
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_FIND_LIBRARY_SUFFIXES ".a")

# Fetch nlohmann/json for JSON parsing
FetchContent_Declare(json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(json)

# Fetch MariaDB Connector/C for MySQL compatibility
FetchContent_Declare(mariadb-connector-c
    GIT_REPOSITORY https://github.com/mariadb-corporation/mariadb-connector-c.git
    GIT_TAG v3.3.8
    GIT_SHALLOW TRUE
)

# Configure MariaDB connector options
set(WITH_MYSQLCOMPAT ON CACHE BOOL "MySQL compatibility")
set(WITH_SSL OPENSSL CACHE STRING "Use OpenSSL")
set(WITH_UNIT_TESTS OFF CACHE BOOL "Don't build unit tests")
set(WITH_CURL OFF CACHE BOOL "Disable CURL")
set(WITH_ZSTD OFF CACHE BOOL "Disable ZSTD")

# Disable all problematic plugins
set(CLIENT_PLUGIN_DIALOG OFF CACHE BOOL "Disable dialog plugin")
set(CLIENT_PLUGIN_SHA256_PASSWORD OFF CACHE BOOL "Disable SHA256 password plugin")
set(CLIENT_PLUGIN_CACHING_SHA2_PASSWORD OFF CACHE BOOL "Disable caching SHA2 password plugin")
set(CLIENT_PLUGIN_MYSQL_CLEAR_PASSWORD OFF CACHE BOOL "Disable clear password plugin")
set(CLIENT_PLUGIN_ED25519 OFF CACHE BOOL "Disable Ed25519 plugin")
set(PLUGIN_AUTH_ED25519 OFF CACHE BOOL "Disable Ed25519 auth plugin")
set(PLUGIN_CACHING_SHA2_PASSWORD OFF CACHE BOOL "Disable caching SHA2 plugin")
set(PLUGIN_MYSQL_CLEAR_PASSWORD OFF CACHE BOOL "Disable clear password plugin")

# Disable plugin installation completely
set(INSTALL_PLUGINDIR OFF CACHE BOOL "Disable plugin directory installation")
set(WITH_EXTERNAL_ZLIB ON CACHE BOOL "Use external zlib")
set(SKIP_PLUGIN_AUTH_ED25519 ON CACHE BOOL "Skip Ed25519 plugin")
set(SKIP_PLUGIN_CACHING_SHA2_PASSWORD ON CACHE BOOL "Skip caching SHA2 plugin")
set(SKIP_PLUGIN_MYSQL_CLEAR_PASSWORD ON CACHE BOOL "Skip clear password plugin")

# Set installation directories
set(CMAKE_INSTALL_LIBDIR lib CACHE STRING "Library installation directory")
set(INSTALL_LIBDIR lib CACHE STRING "Install library directory")
set(CMAKE_INSTALL_PLUGINDIR lib/plugin CACHE STRING "Plugin installation directory")
set(INSTALL_PLUGIN_DESTINATION lib/plugin CACHE STRING "Plugin destination")

FetchContent_MakeAvailable(mariadb-connector-c)

# Fetch OpenSSL for SSH key generation
find_package(OpenSSL REQUIRED)

# Create build directory if it doesn't exist
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR})

# Add executable
add_executable(dbcli
    src/main.cpp
    src/database_manager.cpp
    src/ddl_parser.cpp
    src/ssh_generator.cpp
    src/config_manager.cpp
)

# Include directories
target_include_directories(dbcli PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${mariadb-connector-c_SOURCE_DIR}/include
    ${mariadb-connector-c_BINARY_DIR}/include
)

# Link libraries
target_link_libraries(dbcli PRIVATE
    nlohmann_json::nlohmann_json
    mariadbclient
    OpenSSL::SSL
    OpenSSL::Crypto
    pthread
    dl
    m
)

# Compiler flags for static linking
set_target_properties(dbcli PROPERTIES
    LINK_FLAGS "-static-libgcc -static-libstdc++"
)

# Install target
install(TARGETS dbcli DESTINATION bin)

