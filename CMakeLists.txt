cmake_minimum_required(VERSION 3.16)
project(pew_opus LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

add_compile_options(-Wall -Wextra -Werror)

find_package(PkgConfig REQUIRED)
pkg_check_modules(OPUS REQUIRED IMPORTED_TARGET opus)

add_library(pew_opus_core STATIC src/opus_codec.cpp)
target_include_directories(pew_opus_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(pew_opus_core PUBLIC PkgConfig::OPUS)

enable_testing()
add_executable(test_opus_roundtrip tests/test_opus_roundtrip.cpp)
target_link_libraries(test_opus_roundtrip PRIVATE pew_opus_core)
add_test(NAME opus_roundtrip COMMAND test_opus_roundtrip)

option(PEW_OPUS_WITH_GODOT "Build the Godot 4 GDExtension shared library" OFF)
set(GODOT_CPP_DIR "" CACHE PATH "Path to godot-cpp checkout")

if(PEW_OPUS_WITH_GODOT)
  if(NOT GODOT_CPP_DIR OR NOT EXISTS "${GODOT_CPP_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "PEW_OPUS_WITH_GODOT=ON requires -DGODOT_CPP_DIR=/path/to/godot-cpp")
  endif()
  add_subdirectory("${GODOT_CPP_DIR}" "${CMAKE_BINARY_DIR}/godot-cpp")
  add_library(pew_opus SHARED src/gdextension/pew_opus_extension.cpp)
  target_link_libraries(pew_opus PRIVATE pew_opus_core godot-cpp)
  target_include_directories(pew_opus PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  set_target_properties(pew_opus PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/addons/pew_opus/bin"
    PREFIX "lib"
  )
endif()
