include(GNUInstallDirs)
include_directories(${CMAKE_SOURCE_DIR}/source)

set(SRC
	${CMAKE_SOURCE_DIR}/source/KeyFile.cpp)

# GTest
find_package(GTest REQUIRED)
include_directories(${GTEST_INCLUDE_DIRS})

# Compile static library
add_library(bswinfra STATIC ${SRC})

# Testcases
add_executable(gtest_keyfile_valid gtest_keyfile_valid.cpp)
target_link_libraries(gtest_keyfile_valid
	${LIBS}
	${GMOCK_LIBRARIES}
	${GTEST_LIBRARIES}
	bswinfra)
add_test(NAME gtest_keyfile_valid COMMAND gtest_keyfile_valid)

if(WITH_DEBUG_DEPLOY)
    install(TARGETS gtest_keyfile_valid RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()
