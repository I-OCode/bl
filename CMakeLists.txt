cmake_minimum_required(VERSION 3.15...4.2)

file(READ pyproject.toml BL_PY)
string(REGEX MATCH [[version = "([0-9]+)\.([0-9]+)\.([0-9]+)"]] _ "${BL_PY}")
project(
  bl
  VERSION ${CMAKE_MATCH_1}.${CMAKE_MATCH_2}.${CMAKE_MATCH_3}
  LANGUAGES CXX)

option(BL_PYTHON_BINDINGS "Build Python bindings" OFF)
option(BL_FORMATTER_SPECIALIZATIONS "Enable std::formatter specializations" OFF)
option(BL_SYNTH "Enable support for Verilog/SystemVerilog synthesis" OFF)

if(SKBUILD)
  set(BL_PYTHON_BINDINGS ON)
  set(BL_FORMATTER_SPECIALIZATIONS OFF)
  set(BL_SYNTH ON)
endif()

include(FetchContent)

add_library(bl)
add_library(bl::bl ALIAS bl)

target_sources(
  bl
  PRIVATE bl.cpp cfg.cpp empl.cpp traits.cpp synth.cpp
  PUBLIC FILE_SET HEADERS FILES bl.hpp)

target_compile_features(bl PUBLIC cxx_std_20)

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
  foreach(FILE techmap.v memmap.lib)
    set(BL_FILE_STR "")
    file(READ ${FILE} BL_CONTENTS)
    string(LENGTH "${BL_CONTENTS}" BL_LEN)

    foreach(I RANGE 0 ${BL_LEN} 16384)
      string(SUBSTRING "${BL_CONTENTS}" ${I} 16384 BL_S)
      string(APPEND BL_FILE_STR "R\"(${BL_S})\" ")
    endforeach()

    file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/${FILE}.out "${BL_FILE_STR}")

    target_sources(
      bl
      PRIVATE FILE_SET
              private_headers
              TYPE
              HEADERS
              BASE_DIRS
              ${CMAKE_CURRENT_BINARY_DIR}
              FILES
              ${CMAKE_CURRENT_BINARY_DIR}/${FILE}.out)
  endforeach()

  FetchContent_Declare(
    tiny-process-library
    GIT_REPOSITORY https://gitlab.com/eidheim/tiny-process-library.git
    GIT_TAG 8bbb5a2)

  FetchContent_Declare(
    picojson
    GIT_REPOSITORY https://github.com/kazuho/picojson
    GIT_TAG 111c9be)

  FetchContent_MakeAvailable(tiny-process-library)
  FetchContent_MakeAvailable(picojson)

  target_link_libraries(bl PRIVATE tiny-process-library::tiny-process-library)
  target_include_directories(bl PRIVATE ${picojson_SOURCE_DIR})
  target_compile_definitions(bl PRIVATE BL_SYNTH)
endif()

if(BL_PYTHON_BINDINGS)
  FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11
    GIT_TAG 5017533)

  set(PYBIND11_FINDPYTHON ON)
  if(SKBUILD_SABI_COMPONENT)
    message(STATUS "bl: Using stable ABI version ${SKBUILD_SABI_VERSION}")
    set(PYBIND11_STABLE_ABI ON)
    set(PYBIND11_STABLE_ABI_VERSION
        "${SKBUILD_SABI_VERSION}"
        CACHE STRING "")
  endif()

  FetchContent_MakeAvailable(pybind11)

  pybind11_add_module(pybl THIN_LTO PRECOMPILE py.cpp)
  target_compile_features(pybl PRIVATE cxx_std_20)
  set_target_properties(bl PROPERTIES POSITION_INDEPENDENT_CODE ON)

  if(BL_SYNTH)
    set_target_properties(tiny-process-library
                          PROPERTIES POSITION_INDEPENDENT_CODE ON)
  endif()

  target_link_libraries(pybl PRIVATE bl::bl)
endif()

if(SKBUILD)
  install(TARGETS pybl DESTINATION .)
endif()
