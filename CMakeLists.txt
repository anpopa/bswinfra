# CMake general setup
cmake_minimum_required(VERSION 3.7.2)
project(BaseSoftwareInfrastructure)

option(WITH_TESTS "Build test suite" N)
option(WITH_DEMOS "Build demo binaries" N)
option(WITH_SYSLOG "Build Logger with syslog" N)
option(WITH_DEBUG_DEPLOY "Deploy unit test to the target system" N)
option(WITH_TIDY "Build with clang-tidy" N)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(WITH_TIDY)
	set(CMAKE_CXX_CLANG_TIDY "clang-tidy;-checks=*")
endif()

if(WITH_SYSLOG)
	add_compile_options("-DWITH_SYSLOG")
endif()

# Dependencies
find_package          (PkgConfig REQUIRED)

find_package		  (Threads REQUIRED)
set                   (LIBS ${LIBS} pthread)

# Build
add_subdirectory(source)

if(WITH_DEMOS)
    add_subdirectory(demos)
endif()

if(WITH_TESTS OR WITH_DEBUG_DEPLOY)
    add_subdirectory(tests)
endif()

# Build flags
add_compile_options (
    -Wall
    -Wextra
    -Wno-unused-function
    -Wformat
    -Wno-variadic-macros
    -Wno-strict-aliasing
    -D_FORTIFY_SOURCE=2
    -fstack-protector-strong
    -fwrapv
    -Wformat-signedness
    -Wmissing-include-dirs
    -Wimplicit-fallthrough=5
    -Wunused-parameter
    -Wuninitialized
    -Walloca
    -Wduplicated-branches
    -Wduplicated-cond
    -Wfloat-equal
    -Wshadow
    -Wcast-qual
    -Wconversion
    -Wsign-conversion
    -Wlogical-op
    -Werror
    -Wformat-security
    -Walloc-zero
    -Wcast-align
    -Wredundant-decls
    )

# Status reporting
message (STATUS "SYSTEM_TYPE: "          ${CMAKE_SYSTEM_NAME})
message (STATUS "WITH_TESTS: "           ${WITH_TESTS})
message (STATUS "WITH_DEMOS: "           ${WITH_DEMOS})
message (STATUS "WITH_SYSLOG: "          ${WITH_SYSLOG})
message (STATUS "WITH_TIDY: "            ${WITH_TIDY})
message (STATUS "WITH_DEBUG_DEPLOY: "    ${WITH_DEBUG_DEPLOY})
