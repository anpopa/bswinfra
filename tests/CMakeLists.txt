include(GNUInstallDirs)

# GTest
find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

configure_file(
    ${CMAKE_SOURCE_DIR}/tests/assets/key_file_example.conf
    ${CMAKE_BINARY_DIR}/tests/assets/key_file_example.conf)

set(TEST_ASSET_DIR ${CMAKE_BINARY_DIR}/tests/assets)

# Testcases
add_executable(GTestKeyFile GTestKeyFile.cpp)
target_link_libraries(GTestKeyFile
	${LIBS}
	${GMOCK_LIBRARIES}
	${GTEST_LIBRARIES}
	BSWInfra)
add_test(NAME GTestKeyFile WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/tests/ COMMAND ${CMAKE_CURRENT_BINARY_DIR}/GTestKeyFile)

target_compile_definitions(GTestKeyFile PRIVATE TEST_ASSET_DIR="${TEST_ASSET_DIR}")

add_executable(GTestSafeList GTestSafeList.cpp)
target_link_libraries(GTestSafeList
	${LIBS}
	${GMOCK_LIBRARIES}
	${GTEST_LIBRARIES}
	BSWInfra)
add_test(NAME GTestSafeList WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/tests/ COMMAND ${CMAKE_CURRENT_BINARY_DIR}/GTestSafeList)

add_executable(GTestEventLoop GTestEventLoop.cpp)
target_link_libraries(GTestEventLoop
	${LIBS}
	${GMOCK_LIBRARIES}
	${GTEST_LIBRARIES}
	BSWInfra)
add_test(NAME GTestEventLoop WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/tests/ COMMAND ${CMAKE_CURRENT_BINARY_DIR}/GTestEventLoop)

if(WITH_DEBUG_DEPLOY)
    install(TARGETS GTestKeyFile RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()
