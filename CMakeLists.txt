cmake_minimum_required(VERSION 3.16)
project(atm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(atm_core STATIC
    src/Objects/user.cpp
    src/hashing/SHA256.cpp
    src/hashing/PINtohash.cpp
)
target_include_directories(atm_core PUBLIC src)
