cmake_minimum_required(VERSION 3.10)
project(IPRoutingTable LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(routing_table
    src/main.cpp
    src/StringUtils.cpp
    src/IPv4Address.cpp
    src/Prefix.cpp
    src/RoutingEntry.cpp
    src/BinaryTrie.cpp
    src/BinaryTrieMaintenance.cpp
    src/RoutingTable.cpp
    src/ConsoleMenu.cpp
    src/TestRunner.cpp
)
target_include_directories(routing_table PRIVATE include)

if(MSVC)
    target_compile_options(routing_table PRIVATE /W4)
else()
    target_compile_options(routing_table PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_test(NAME automatic_tests COMMAND routing_table --test)

if(WIN32)
    add_executable(routing_table_gui WIN32
        src/gui_main.cpp
        src/StringUtils.cpp
        src/IPv4Address.cpp
        src/Prefix.cpp
        src/RoutingEntry.cpp
        src/BinaryTrie.cpp
        src/BinaryTrieMaintenance.cpp
        src/RoutingTable.cpp
        src/TestRunner.cpp
    )
    target_include_directories(routing_table_gui PRIVATE include)
    if(MSVC)
        target_compile_options(routing_table_gui PRIVATE /W4)
    endif()
endif()