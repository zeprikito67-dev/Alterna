cmake_minimum_required(VERSION 3.21)

# Geode v5+ exige C++23 (ver guia de migração v4 -> v5 na doc oficial).
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64")
set(CMAKE_CXX_VISIBILITY_PRESET hidden)

project(AlternativeSpamCorrector VERSION 1.0.0)

# Compila todos os .cpp dentro de src/ (inclui src/hooks/).
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_library(${PROJECT_NAME} SHARED ${SOURCES})

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Defina a variável de ambiente GEODE_SDK apontando para o Geode SDK.")
else()
    message(STATUS "Geode SDK encontrado: $ENV{GEODE_SDK}")
endif()

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})
