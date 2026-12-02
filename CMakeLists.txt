cmake_minimum_required(VERSION 3.18)
project(cudd_native LANGUAGES C CXX)

option(CUDD_NATIVE_BUILD_CLI "Build the logic2bdd command-line tool" ON)
option(CUDD_NATIVE_BUILD_PYTHON "Build the Python extension module" OFF)
# dddmp (Politecnico di Torino) is not under an open-source license, so it is not part of
# this repository. Without it the command-line tool writes BDDs with our own DDDMP writer;
# only reading BDD files (-continue) and building many BDDs (-manybdds) need dddmp. To build with
# it, point CUDD_NATIVE_DDDMP_DIR at the dddmp directory of the CUDD 3.0.0 sources.
option(CUDD_NATIVE_WITH_DDDMP "Compile the dddmp package (reading BDD files in the CLI)" OFF)
set(CUDD_NATIVE_DDDMP_DIR "" CACHE PATH "dddmp sources, for CUDD_NATIVE_WITH_DDDMP")

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# --- config.h (what CUDD's autotools configure step used to generate) -----------------
include(CheckIncludeFile)
include(CheckSymbolExists)
include(CheckTypeSize)
foreach(header assert.h float.h inttypes.h limits.h math.h stddef.h stdint.h stdlib.h
               string.h strings.h unistd.h sys/resource.h sys/stat.h sys/time.h
               sys/times.h sys/types.h sys/wait.h)
  string(TOUPPER "HAVE_${header}" var)
  string(REGEX REPLACE "[/.]" "_" var "${var}")
  check_include_file("${header}" ${var})
endforeach()
# libm only exists on Unix-like systems; MSVC has the math functions in its C runtime, and
# requiring m there makes every check below fail to link.
find_library(MATH_LIBRARY m)
if(MATH_LIBRARY)
  set(CMAKE_REQUIRED_LIBRARIES ${MATH_LIBRARY})
endif()
check_symbol_exists(getrlimit "sys/resource.h" HAVE_GETRLIMIT)
check_symbol_exists(getrusage "sys/resource.h" HAVE_GETRUSAGE)
check_symbol_exists(sysconf "unistd.h" HAVE_SYSCONF)
check_symbol_exists(gethostname "unistd.h" HAVE_GETHOSTNAME)
check_symbol_exists(pow "math.h" HAVE_POW)
check_symbol_exists(powl "math.h" HAVE_POWL)
check_symbol_exists(sqrt "math.h" HAVE_SQRT)
check_symbol_exists(strchr "string.h" HAVE_STRCHR)
check_symbol_exists(strstr "string.h" HAVE_STRSTR)
unset(CMAKE_REQUIRED_LIBRARIES)
if(MSVC)
  # The C runtime always has powl; CUDD's fallback would clash with its declaration.
  set(HAVE_POWL 1)
endif()
check_type_size(int SIZEOF_INT)
check_type_size(long SIZEOF_LONG)
check_type_size("long double" SIZEOF_LONG_DOUBLE)
check_type_size("void*" SIZEOF_VOID_P_VALUE)
configure_file(cmake/config.h.in ${CMAKE_CURRENT_BINARY_DIR}/config/config.h)

# --- CUDD (with David Fernández-Amorós's changes) ------------------------------------
set(CUDD_DIR ${CMAKE_CURRENT_SOURCE_DIR}/vendor/cudd)
file(GLOB CUDD_SOURCES
  ${CUDD_DIR}/cudd/*.c ${CUDD_DIR}/mtr/*.c ${CUDD_DIR}/st/*.c ${CUDD_DIR}/util/*.c
  ${CUDD_DIR}/epd/*.c)
if(CUDD_NATIVE_WITH_DDDMP)
  if(NOT EXISTS "${CUDD_NATIVE_DDDMP_DIR}/dddmp.h")
    message(FATAL_ERROR "CUDD_NATIVE_WITH_DDDMP needs CUDD_NATIVE_DDDMP_DIR: the dddmp "
                        "directory of the CUDD 3.0.0 sources (not included here).")
  endif()
  file(GLOB DDDMP_SOURCES ${CUDD_NATIVE_DDDMP_DIR}/*.c)
  list(APPEND CUDD_SOURCES ${DDDMP_SOURCES})
endif()
list(FILTER CUDD_SOURCES EXCLUDE REGEX "/test[a-z]*\\.c$")
# Process-management helpers that CUDD itself does not use and that need POSIX.
list(FILTER CUDD_SOURCES EXCLUDE REGEX "/util/(pipefork|cpu_stats)\\.c$")
add_library(cudd STATIC ${CUDD_SOURCES} ${CUDD_DIR}/cplusplus/cuddObj.cc)
target_include_directories(cudd PUBLIC
  ${CMAKE_CURRENT_BINARY_DIR}/config
  ${CUDD_DIR}/cudd ${CUDD_DIR}/mtr ${CUDD_DIR}/st ${CUDD_DIR}/util ${CUDD_DIR}/epd
  ${CUDD_DIR}/cplusplus)
if(CUDD_NATIVE_WITH_DDDMP)
  target_include_directories(cudd PUBLIC ${CUDD_NATIVE_DDDMP_DIR})
endif()
if(MATH_LIBRARY)
  target_link_libraries(cudd PUBLIC ${MATH_LIBRARY})
endif()
if(MSVC)
  target_compile_definitions(cudd PUBLIC _CRT_SECURE_NO_WARNINGS)
else()
  # CUDD is old C: keep its warnings out of the build log.
  target_compile_options(cudd PRIVATE $<$<COMPILE_LANGUAGE:C>:-w>)
endif()

# --- Logic2BDD -----------------------------------------------------------------------
set(L2B_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src/logic2bdd)
file(GLOB L2B_SOURCES ${L2B_DIR}/*.cpp ${L2B_DIR}/generated/*.cpp)
list(FILTER L2B_SOURCES EXCLUDE REGEX "/Logic2BDD\\.cpp$")
add_library(logic2bdd_core STATIC ${L2B_SOURCES})
target_include_directories(logic2bdd_core PUBLIC ${L2B_DIR} ${L2B_DIR}/generated)
target_link_libraries(logic2bdd_core PUBLIC cudd)
if(NOT CUDD_NATIVE_WITH_DDDMP)
  target_compile_definitions(logic2bdd_core PUBLIC L2B_NO_DDDMP)
endif()

if(CUDD_NATIVE_BUILD_CLI)
  add_executable(logic2bdd ${L2B_DIR}/Logic2BDD.cpp)
  target_link_libraries(logic2bdd PRIVATE logic2bdd_core)
endif()

# --- Python extension (flamapy_cudd._core) --------------------------------------------
if(CUDD_NATIVE_BUILD_PYTHON)
  find_package(Python REQUIRED COMPONENTS Interpreter Development.Module)
  find_package(pybind11 CONFIG REQUIRED)
  pybind11_add_module(_core MODULE src/python/module.cpp)
  target_link_libraries(_core PRIVATE logic2bdd_core)
  install(TARGETS _core LIBRARY DESTINATION flamapy_cudd)
endif()
