cmake_minimum_required(VERSION 3.16)
project(DeviceMonitor C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Use the CMake files that Boost itself installs.
if(POLICY CMP0167)
    cmake_policy(SET CMP0167 NEW)
endif()

find_package(Boost REQUIRED)
find_package(Threads REQUIRED)

if(MSVC)
    add_compile_options(/W4)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra)
endif()

# Everything except the two main() functions, so the tests can use it too.
add_library(device_monitor STATIC
    src/args.cpp
    src/logger.cpp
    src/message_handler.cpp
    src/parser.cpp
    src/server.cpp)
target_link_libraries(device_monitor PUBLIC Boost::headers Threads::Threads)
if(WIN32)
    target_compile_definitions(device_monitor PUBLIC _WIN32_WINNT=0x0A00)
    target_link_libraries(device_monitor PUBLIC ws2_32 mswsock)
endif()

add_executable(server src/server_main.cpp)
target_link_libraries(server PRIVATE device_monitor)

add_executable(client src/client.cpp)
target_link_libraries(client PRIVATE device_monitor)

# Plain C, so the device firmware can use the same files.
add_library(packet STATIC protocol/packet.c)

enable_testing()
foreach(test_name test_parser test_message_handler test_server)
    add_executable(${test_name} tests/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE device_monitor)
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES TIMEOUT 30)
endforeach()

add_executable(test_packet tests/test_packet.cpp)
target_link_libraries(test_packet PRIVATE packet)
add_test(NAME test_packet COMMAND test_packet)
set_tests_properties(test_packet PROPERTIES TIMEOUT 30)
