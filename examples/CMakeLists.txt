cmake_minimum_required(VERSION 3.10)


project(util_examples)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# Set C++ standard
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Platform detection
# if(WIN32)
#     message(STATUS "Building for Windows platform")
#     set(PLATFORM_NAME "Windows")
# elseif(UNIX)
#     message(STATUS "Building for Unix/Linux platform")
#     set(PLATFORM_NAME "Unix/Linux")
# else()
#     message(WARNING "Unknown platform detected")
#     set(PLATFORM_NAME "Unknown")
# endif()

# Include directories
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/../include)

if(WIN32)
    foreach(cfg IN LISTS CMAKE_CONFIGURATION_TYPES)
        string(TOUPPER ${cfg} cfg_uc)
        set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${cfg_uc} ${CMAKE_CURRENT_SOURCE_DIR}/bin)
    endforeach()
else()
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/bin)
endif()


# Add subdirectories
add_subdirectory(udp_logger)
