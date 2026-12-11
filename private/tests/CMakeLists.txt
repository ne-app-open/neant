# SPDX-License-Identifier: Apache-2.0
# Copyright 2026, Ne.app
# Licensed under the Apache License, Version 2.0 (see LICENSE file)
# Official repository: https://github.com/ne-app-eu/src

# Host-side unit tests (GoogleTest). The real NeAnt sources are compiled for the host
# and linked against small kernel fakes, so tests run without booting nekrnl.
#
#   cmake -S private/tests -B build/tests -G Ninja -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
#   cmake --build build/tests
#   ctest --test-dir build/tests --output-on-failure

cmake_minimum_required(VERSION 3.20)

project(NeAntHostTests LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 17)

include(FetchContent)

FetchContent_Declare(
	googletest
	URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
	DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(googletest)

enable_testing()
include(GoogleTest)

set(NEANT_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(NEKRNL_ROOT ${NEANT_ROOT}/../nekrnl)

set(NEANT_KERNEL_INCLUDES
	${NEANT_ROOT}/public
	${NEKRNL_ROOT}/private
	${NEKRNL_ROOT}/private/libSystem
	${NEKRNL_ROOT}/private/libMsg
	${NEKRNL_ROOT}/private/libPOSIX
	${NEKRNL_ROOT}/private/libPThread
	${NEKRNL_ROOT}/private/libThread
	${NEKRNL_ROOT}/private/libDDK
	${NEKRNL_ROOT}/public/src
	${NEKRNL_ROOT}/public/frameworks
)

#################################################################################
# SIMD (CommonCore). Built twice: once with runtime AVX dispatch, once SSE2-only.
# The exported memcpy/memset/memcmp are renamed so they do not clash with the CRT.
#################################################################################

set(NEANT_COMMON_DIR ${NEANT_ROOT}/private/src/common)

function(neant_add_simd_variant NAME PREFIX)
	add_library(${NAME} STATIC ${NEANT_COMMON_DIR}/Config+SIMD+x64.c)
	target_include_directories(${NAME} PRIVATE ${NEANT_KERNEL_INCLUDES})
	target_compile_options(${NAME} PRIVATE -ffreestanding -fno-builtin -msse2)
	target_compile_definitions(${NAME} PRIVATE
		__SAPI_INTERNAL__
		__NEOSKRNL__
		memcpy=${PREFIX}_memcpy
		memset=${PREFIX}_memset
		memcmp=${PREFIX}_memcmp
		${ARGN}
	)
endfunction()

neant_add_simd_variant(neant_simd_avx neant_avx)
neant_add_simd_variant(neant_simd_sse2 neant_sse2 NE_SIMD_NO_AVX)

add_executable(neant_simd_tests ${NEANT_COMMON_DIR}/test/SIMD+x64.test.cpp)
target_link_libraries(neant_simd_tests PRIVATE neant_simd_avx neant_simd_sse2 GTest::gtest_main)
gtest_discover_tests(neant_simd_tests)

#################################################################################
# BaseAPI (CAS, PAS, NDS, LWAS).
#################################################################################

set(NEANT_BASEAPI_DIR ${NEANT_ROOT}/private/src/baseapi)
list(APPEND NEANT_KERNEL_INCLUDES ${NEANT_ROOT}/private/src/consolehost)

file(GLOB NEANT_BASEAPI_SOURCES CONFIGURE_DEPENDS ${NEANT_BASEAPI_DIR}/src/*.cpp)

set(NEANT_BASEAPI_DEFINES __ne_arch=8064)

add_library(neant_baseapi STATIC ${NEANT_BASEAPI_SOURCES})
target_include_directories(neant_baseapi PUBLIC ${NEANT_KERNEL_INCLUDES} PRIVATE ${NEANT_BASEAPI_DIR}/src)
target_compile_options(neant_baseapi PRIVATE -ffreestanding -fno-exceptions -fno-rtti)
target_compile_definitions(neant_baseapi PUBLIC ${NEANT_BASEAPI_DEFINES})

add_library(neant_baseapi_bridge STATIC ${NEANT_BASEAPI_DIR}/test/BaseApiBridge.cpp)
target_link_libraries(neant_baseapi_bridge PUBLIC neant_baseapi)
target_compile_options(neant_baseapi_bridge PRIVATE -ffreestanding -fno-exceptions -fno-rtti)

add_executable(neant_baseapi_tests
	${NEANT_BASEAPI_DIR}/test/KernelFakes.cpp
	${NEANT_BASEAPI_DIR}/test/BaseDll+CAS.test.cpp
	${NEANT_BASEAPI_DIR}/test/BaseDll+PAS.test.cpp
	${NEANT_BASEAPI_DIR}/test/BaseDll+NDS.test.cpp
	${NEANT_BASEAPI_DIR}/test/BaseDll+LWAS.test.cpp
	${NEANT_BASEAPI_DIR}/test/BaseDll+CHS.test.cpp
	${NEANT_BASEAPI_DIR}/test/BaseDll+ConIO.test.cpp
)
target_link_libraries(neant_baseapi_tests PRIVATE neant_baseapi_bridge neant_baseapi GTest::gtest_main)
gtest_discover_tests(neant_baseapi_tests)

# END
