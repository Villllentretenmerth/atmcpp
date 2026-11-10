cmake_minimum_required(VERSION 3.16)

project(atm LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(atm_core STATIC
    src/Objects/user.cpp
)
target_include_directories(atm_core PUBLIC src)
