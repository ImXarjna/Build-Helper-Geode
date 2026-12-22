cmake_minimum_required(VERSION 3.21)
project(BuilderHelper VERSION 0.2.0)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
)

if (NOT DEFINED CMAKE_CXX_STANDARD OR CMAKE_CXX_STANDARD LESS 20)
    set(CMAKE_CXX_STANDARD 20)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if ("${CMAKE_SYSTEM_NAME}" STREQUAL "iOS" OR IOS)
    set(CMAKE_OSX_ARCHITECTURES "arm64")
else()
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

# Cari Geode SDK - ini yang bikin setup_geode_mod ke-detect
if (DEFINED ENV{GEODE_SDK})
    include($ENV{GEODE_SDK}/cmake/Geode.cmake)
elseif (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/geode-sdk-clone/cmake/Geode.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/geode-sdk-clone/cmake/Geode.cmake")
elseif (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Geode.cmake")
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/Geode.cmake")
else()
    include(Geode)
endif()

setup_geode_mod(${PROJECT_NAME})
