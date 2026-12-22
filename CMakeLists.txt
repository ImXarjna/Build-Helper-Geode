cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
endif()

project(BuilderHelper VERSION 0.2.0)

if(NOT DEFINED ENV{GEODE_SDK})
  message(FATAL_ERROR "Unable to find Geode SDK! Make sure GEODE_SDK is set")
endif()

message(STATUS "Found GEODE_SDK: $ENV{GEODE_SDK}")

# FIX: libgeode.so di SDK hasil clone itu file LFS palsu, jadi kita
# salin Geode.android64.so yang asli jadi libgeode.so biar linker nemu
# UDAH DIBENERIN: 5.11.2 -> 6.0.0 (sesuai sdk di .yml lu)
if(ANDROID)
  set(GEODE_LINK_DIR "$ENV{GEODE_SDK}/loader/include/link/android64")
  set(GEODE_LOADER_SO "$ENV{GEODE_SDK}/bin/6.0.0/Geode.android64.so")
  if(NOT EXISTS "${GEODE_LOADER_SO}")
    file(GLOB GEODE_LOADER_SO_GLOB "$ENV{GEODE_SDK}/bin/*/Geode.android64.so")
    list(GET GEODE_LOADER_SO_GLOB 0 GEODE_LOADER_SO)
  endif()
  if(EXISTS "${GEODE_LOADER_SO}" AND NOT EXISTS "${GEODE_LINK_DIR}/libgeode.so")
    message(STATUS "Fixing missing libgeode.so from ${GEODE_LOADER_SO}")
    file(COPY "${GEODE_LOADER_SO}" DESTINATION "${GEODE_LINK_DIR}")
    file(RENAME "${GEODE_LINK_DIR}/Geode.android64.so" "${GEODE_LINK_DIR}/libgeode.so")
  endif()
endif()

add_subdirectory("$ENV{GEODE_SDK}" "${CMAKE_CURRENT_BINARY_DIR}/geode")

add_library(${PROJECT_NAME} SHARED src/main.cpp)
target_link_libraries(${PROJECT_NAME} geode)
setup_geode_mod(${PROJECT_NAME})
