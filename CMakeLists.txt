cmake_minimum_required (VERSION 3.24)
project("client_server_app" CXX)# VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

file(GLOB SOURCES "src/*.cpp")

set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads REQUIRED)

find_package(criptolib REQUIRED)

# conan-center рецепт openssl не задаёт includedirs, поэтому заголовки
# openssl не пробрасываются через импортированные таргеты. Находим их через
# CMAKE_INCLUDE_PATH, который выставляет conan_toolchain.cmake.
find_path(OPENSSL_INCLUDE_DIR NAMES openssl/ssl.h REQUIRED)

add_executable (${PROJECT_NAME} ${SOURCES})
# criptolib::criptolib тянет openssl транзитивно, но его публичные заголовки
# включают <openssl/*.h>, поэтому подключаем OpenSSL явно.
target_link_libraries("${PROJECT_NAME}" PRIVATE Threads::Threads criptolib::criptolib OpenSSL::SSL OpenSSL::Crypto)

# Подключаем заголовки
target_include_directories(${PROJECT_NAME} PRIVATE 
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${OPENSSL_INCLUDE_DIR}
)

target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)