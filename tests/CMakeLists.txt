include(GNUInstallDirs)

# GTest
find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

configure_file(
    ${CMAKE_SOURCE_DIR}/tests/assets/key_file_example.conf
    ${CMAKE_BINARY_DIR}/tests/assets/key_file_example.conf)

# Testcases
add_executable(gtest_keyfile_valid gtest_keyfile_valid.cpp)
target_link_libraries(gtest_keyfile_valid
	${LIBS}
	${GMOCK_LIBRARIES}
	${GTEST_LIBRARIES}
	BSWInfra)
add_test(NAME gtest_keyfile_valid WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/tests COMMAND gtest_keyfile_valid)

if(WITH_DEBUG_DEPLOY)
    install(TARGETS gtest_keyfile_valid RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()
