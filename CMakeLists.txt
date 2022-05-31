cmake_minimum_required(VERSION 3.7.2)
project(BSWInfra)

set(CMAKE_CXX_STANDARD 17)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING
        "Choose the type of build: Debug, Release, RelWithDebInfo, MinSizeRel." FORCE)
endif()

# Add support for coverage analysis
if(CMAKE_BUILD_TYPE STREQUAL Coverage)
    set(COVERAGE_EXCLUDES
        "*/demos/*"
        "*/build/*"
        "*/tests/*"
    )
    set(COVERAGE_BASE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)
    set(COVERAGE_BRANCH_COVERAGE ON)
    set(COVERAGE_THRESHOLD_LINE 90)
    set(COVERAGE_THRESHOLD_FUNCTION 90)

    include(CoverageTarget)
endif()

# options
option(WITH_TESTS "Build test suite" OFF)
option(WITH_DEMOS "Build demo binaries" OFF)
option(WITH_SYSLOG "Build with syslog" OFF)
option(WITH_JOURNALD "Build with systemd-journal" OFF)

# checks
if(WITH_SYSLOG AND WITH_JOURNALD)
    message(FATAL_ERROR "Cannot configure syslog and journald logger backend at the same time")
endif()

if(WITH_JOURNALD)
    if(NOT ${CMAKE_SYSTEM_NAME} STREQUAL Linux)
	    message(FATAL_ERROR "journald is only available on Linux")
    endif()
endif()


# compile options
# Build flags
LIST(APPEND COMPILE_OPTIONS 
    #-Werror # enable once all warnings are fixed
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
    -Wformat-security
    -Walloc-zero
    -Wcast-align
    -Wredundant-decls
    -Wno-unknown-warning-option
)

if(WITH_SYSLOG)
	LIST(APPEND COMPILE_DEFINITIONS "WITH_SYSLOG")
endif()

if(WITH_JOURNALD)
	LIST(APPEND COMPILE_DEFINITIONS "WITH_JOURNALD")
endif()

# dependencies
find_package          (PkgConfig REQUIRED)
find_package		  (Threads REQUIRED)

# library sources
LIST(APPEND LIB_SRC
		src/Application.cpp
        src/KeyFile.cpp
		src/Logger.cpp)

if (${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
    LIST(APPEND LIB_SRC
		src/EPEventLoop.cpp
		src/EPTimer.cpp
		src/EPUserEvent.cpp
		src/EPInotify.cpp
		src/EPPollable.cpp
    )
else()
    LIST(APPEND LIB_SRC
		src/KQTimer.cpp
		src/KQEventLoop.cpp
		src/KQUserEvent.cpp
		src/KQPathEvent.cpp
		src/KQPollable.cpp
		)
endif()

# library
add_library(${PROJECT_NAME} STATIC ${LIB_SRC})
target_link_libraries(${PROJECT_NAME} PUBLIC pthread)
target_include_directories(${PROJECT_NAME} PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_compile_options( ${PROJECT_NAME} PRIVATE ${COMPILE_OPTIONS})
target_compile_definitions( ${PROJECT_NAME} PUBLIC ${COMPILE_DEFINITIONS})

# demo
if(WITH_DEMOS)
    # Logger Demo
    if (${CMAKE_SYSTEM_NAME} STREQUAL Linux)
        if(WITH_JOURNALD)
            pkg_check_modules       (LIBSYSTEMD libsystemd REQUIRED)
            LIST(APPEND DEMO_LIBS   PkgConfig::libsystemd)
        endif()
    endif()

    # KeyFile Demo
    add_executable(keyfile_demo 
                    demo/keyfile_demo.cpp)
    target_link_libraries(keyfile_demo ${DEMO_LIBS} ${PROJECT_NAME})
    install(TARGETS keyfile_demo RUNTIME DESTINATION bin)

    # Logger Demo
    add_executable(logger_demo
                    demo/logger_demo.cpp)
    target_link_libraries(logger_demo ${DEMO_LIBS} ${PROJECT_NAME})
    install(TARGETS logger_demo RUNTIME DESTINATION bin)

    # Events Demo
    add_executable(events_demo
                    demo/events_demo.cpp)
    target_link_libraries(events_demo ${DEMO_LIBS} ${PROJECT_NAME})
    install(TARGETS events_demo RUNTIME DESTINATION bin)
endif()

# test
if(WITH_TESTS)
    enable_testing()

    # GTest
    find_package(GTest REQUIRED)

    configure_file(
        ${CMAKE_CURRENT_SOURCE_DIR}/test/assets/key_file_example.conf
        ${CMAKE_CURRENT_BINARY_DIR}/test/assets/key_file_example.conf)

    # Testcases
    add_executable(gtest_keyfile_valid 
        test/gtest_keyfile_valid.cpp)
    target_compile_options(gtest_keyfile_valid PRIVATE ${COMPILE_OPTIONS})
    target_include_directories(gtest_keyfile_valid PRIVATE ${GTEST_INCLUDE_DIRS})
    target_link_libraries(gtest_keyfile_valid
	    ${PROJECT_NAME}
	    GTest::gtest
        GTest::gmock
    )
    install(TARGETS gtest_keyfile_valid RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

    add_test(   NAME gtest_keyfile_valid 
                WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
                COMMAND $<TARGET_FILE:gtest_keyfile_valid>
    )

endif()

# Status reporting
message (STATUS "CMAKE_BUILD_TYPE: "     ${CMAKE_BUILD_TYPE})
message (STATUS "SYSTEM_TYPE: "          ${CMAKE_SYSTEM_NAME})
message (STATUS "WITH_SYSLOG: "          ${WITH_SYSLOG})
message (STATUS "WITH_JOURNALD: "        ${WITH_JOURNALD})
message (STATUS "WITH_TESTS: "           ${WITH_TESTS})
message (STATUS "WITH_DEMOS: "           ${WITH_DEMOS})
