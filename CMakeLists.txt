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
if(ANDROID)
  set(GEODE_LINK_DIR "$ENV{GEODE_SDK}/loader/include/link/android64")
  set(GEODE_LOADER_SO "$ENV{GEODE_SDK}/bin/5.11.2/Geode.android64.so")
  if(EXISTS "${GEODE_LOADER_SO}" AND NOT EXISTS "${GEODE_LINK_DIR}/libgeode.so")
    message(STATUS "Fixing missing libgeode.so from Geode.android64.so")
    file(COPY "${GEODE_LOADER_SO}" DESTINATION "${GEODE_LINK_DIR}")
    file(RENAME "${GEODE_LINK_DIR}/Geode.android64.so" "${GEODE_LINK_DIR}/libgeode.so")
  endif()
endif()

add_subdirectory("$ENV{GEODE_SDK}" "${CMAKE_CURRENT_BINARY_DIR}/geode")

add_library(${PROJECT_NAME} SHARED src/main.cpp)
target_link_libraries(${PROJECT_NAME} geode)
setup_geode_mod(${PROJECT_NAME})
