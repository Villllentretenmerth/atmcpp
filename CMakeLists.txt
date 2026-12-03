cmake_minimum_required(VERSION 3.16)
project(atm LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /utf-8)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

option(BUILD_GUI "Build Qt Widgets GUI target (atm_gui)" ON)

find_package(libpqxx CONFIG REQUIRED)
find_package(GTest CONFIG REQUIRED)

add_library(atm_core STATIC
    src/obj/user.cpp
    src/hashing/SHA256.cpp
    src/hashing/PINtohash.cpp
    src/finstmach/atmstates.cpp
    src/db/storage.cpp
    src/bank_rules/auth_rules.cpp
    src/bank_rules/bank_service.cpp
    src/bank_rules/admin_service.cpp
)

target_include_directories(atm_core PUBLIC src)
target_link_libraries(atm_core PUBLIC libpqxx::pqxx)

add_executable(atm src/main.cpp)
target_link_libraries(atm PRIVATE atm_core)
target_compile_definitions(atm PRIVATE ATM_SCHEMA_PATH="${CMAKE_SOURCE_DIR}/sql/create_tables.sql")

if(BUILD_GUI)
    find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
    find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

    add_executable(atm_gui
        src/gui/main_gui.cpp
        src/gui/atm_window.h
        src/gui/atm_window.cpp
    )

    set_target_properties(atm_gui PROPERTIES
        AUTOMOC ON
        WIN32_EXECUTABLE OFF
    )

    target_link_libraries(atm_gui PRIVATE atm_core Qt${QT_VERSION_MAJOR}::Widgets)
    target_compile_definitions(atm_gui PRIVATE ATM_SCHEMA_PATH="${CMAKE_SOURCE_DIR}/sql/create_tables.sql")
endif()

enable_testing()

add_executable(atm_tests
    tests/user_test.cpp
    tests/fsm_test.cpp
    tests/hashing_test.cpp
    tests/bank_service_test.cpp
)

target_link_libraries(atm_tests PRIVATE atm_core GTest::gtest GTest::gtest_main)

add_test(NAME atm_tests COMMAND atm_tests)