include(GNUInstallDirs)

# GTest
find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

configure_file(
    ${CMAKE_SOURCE_DIR}/tests/assets/key_file_example.conf
    ${CMAKE_BINARY_DIR}/tests/assets/key_file_example.conf)

# Testcases
add_executable(GTestKeyFile GTestKeyFile.cpp)
target_link_libraries(GTestKeyFile
	${LIBS}
	${GMOCK_LIBRARIES}
	${GTEST_LIBRARIES}
	BSWInfra)
add_test(NAME GTestKeyFile WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/tests COMMAND GTestKeyFile)

if(WITH_DEBUG_DEPLOY)
    install(TARGETS GTestKeyFile RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()
