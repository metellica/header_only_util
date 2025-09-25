cmake_minimum_required(VERSION 3.10)

project(udp_logger_examples)

add_executable(simple_udp_logger_client simple.cpp)
add_executable(simple_udp_logger_server server.cpp)