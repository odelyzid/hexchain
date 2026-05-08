cmake_minimum_required(VERSION 3.20)
project(hexchain VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(HEXCHAIN_USE_OPENSSL "Use OpenSSL for SHA-256" ON)

add_library(hexchain_core STATIC
    src/lattice_geometry.cpp
    src/lattice_store.cpp
    src/block.cpp
    src/validator.cpp
)
target_include_directories(hexchain_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
target_compile_options(hexchain_core PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

find_package(Threads REQUIRED)
target_link_libraries(hexchain_core PUBLIC Threads::Threads)

if(HEXCHAIN_USE_OPENSSL)
    find_package(OpenSSL REQUIRED)
    target_compile_definitions(hexchain_core PUBLIC HEXCHAIN_USE_OPENSSL=1)
    target_link_libraries(hexchain_core PUBLIC OpenSSL::Crypto)
else()
    message(FATAL_ERROR "OpenSSL is required for SHA-256 in this build.")
endif()

add_executable(hexchain_node src/main.cpp)
target_link_libraries(hexchain_node PRIVATE hexchain_core)

include(GNUInstallDirs)
install(TARGETS hexchain_node RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
