cmake_minimum_required(VERSION 3.15...4.2)

string(COMPARE EQUAL "${SKBUILD_PROJECT_NAME}" "python_bl" _bl_py)
set(_bl_pybind11_src ${CMAKE_CURRENT_SOURCE_DIR}/pybind11)
set(_bl_picojson_src ${CMAKE_CURRENT_SOURCE_DIR}/picojson)
set(_bl_tinyproclib_src ${CMAKE_CURRENT_SOURCE_DIR}/tiny-process-library)

file(READ pyproject.toml _bl_pyproject_toml)
string(REGEX MATCH [[version = "([0-9]+)\.([0-9]+)\.([0-9]+)"]] _
             "${_bl_pyproject_toml}")

project(
  bl
  VERSION ${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${CMAKE_MATCH_3}
  LANGUAGES CXX)

option(BL_PYTHON_BINDINGS "Build Python bindings" OFF)
option(BL_FORMATTER_SPECIALIZATIONS "Enable std::formatter specializations" OFF)
option(BL_SYNTH "Enable support for Verilog/SystemVerilog synthesis" OFF)

if(_bl_py)
  set(BL_PYTHON_BINDINGS ON)
  set(BL_FORMATTER_SPECIALIZATIONS OFF)
  set(BL_SYNTH ON)
endif()

add_library(bl)
add_library(bl::bl ALIAS bl)

target_sources(
  bl
  PRIVATE bl.cpp cfg.cpp empl.cpp traits.cpp synth.cpp
  PUBLIC FILE_SET HEADERS FILES bl.hpp)

target_compile_features(bl PUBLIC cxx_std_20)

set_target_properties(
  bl
  PROPERTIES CXX_STANDARD 20
             CXX_STANDARD_REQUIRED ON
             CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(bl PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_compile_definitions(bl PUBLIC BL_VERSION="${PROJECT_VERSION}")
target_compile_definitions(bl INTERFACE BL_MAJOR=${PROJECT_VERSION_MAJOR})
target_compile_definitions(bl INTERFACE BL_MINOR=${PROJECT_VERSION_MINOR})
target_compile_definitions(bl INTERFACE BL_PATCH=${PROJECT_VERSION_PATCH})

if(BL_FORMATTER_SPECIALIZATIONS)
  target_compile_definitions(bl INTERFACE BL_FORMATTER_SPECIALIZATIONS)
endif()

if(BL_SYNTH)
  foreach(_bl_file techmap.v memmap.lib)
    set(_bl_file_str "")
    file(READ ${_bl_file} _bl_contents)
    string(LENGTH "${_bl_contents}" _bl_len)

    # Split long strings into chunks to avoid an error on older MSVC.
    foreach(_bl_i RANGE 0 ${_bl_len} 16384)
      string(SUBSTRING "${_bl_contents}" ${_bl_i} 16384 _bl_s)
      string(APPEND _bl_file_str "R\"(${_bl_s})\" ")
    endforeach()

    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/${_bl_file}.out "${_bl_file_str}")

    target_sources(
      bl
      PRIVATE FILE_SET
              private_headers
              TYPE
              HEADERS
              BASE_DIRS
              ${CMAKE_CURRENT_BINARY_DIR}
              FILES
              ${CMAKE_CURRENT_BINARY_DIR}/${_bl_file}.out)
  endforeach()

  add_subdirectory(${_bl_tinyproclib_src})
  target_link_libraries(bl PRIVATE tiny-process-library::tiny-process-library)

  target_sources(
    bl
    PRIVATE FILE_SET
            private_headers
            TYPE
            HEADERS
            BASE_DIRS
            ${_bl_picojson_src}
            FILES
            ${_bl_picojson_src}/picojson.h)

  target_compile_definitions(bl PRIVATE BL_SYNTH)
endif()

if(BL_PYTHON_BINDINGS)
  set(PYBIND11_FINDPYTHON ON)
  if(SKBUILD_SABI_COMPONENT)
    message(STATUS "bl: Using stable ABI version ${SKBUILD_SABI_VERSION}")
    set(PYBIND11_STABLE_ABI ON)
    set(PYBIND11_STABLE_ABI_VERSION
        "${SKBUILD_SABI_VERSION}"
        CACHE STRING "")
  endif()

  add_subdirectory(${_bl_pybind11_src})

  pybind11_add_module(pybl THIN_LTO PRECOMPILE py.cpp)
  target_compile_features(pybl PRIVATE cxx_std_20)

  set_target_properties(
    pybl
    PROPERTIES CXX_STANDARD 20
               CXX_STANDARD_REQUIRED ON
               CXX_EXTENSIONS OFF)

  set_target_properties(bl PROPERTIES POSITION_INDEPENDENT_CODE ON)

  if(BL_SYNTH)
    set_target_properties(tiny-process-library
                          PROPERTIES POSITION_INDEPENDENT_CODE ON)
  endif()

  target_link_libraries(pybl PRIVATE bl::bl)
endif()

if(_bl_py)
  install(TARGETS pybl DESTINATION .)
endif()
