# KeyFile Demo
set(KEYFILE_DEMO_NAME keyfile_demo)
set(KEYFILE_DEMO_SRC keyfile_demo.cpp)
add_executable(${KEYFILE_DEMO_NAME} ${KEYFILE_DEMO_SRC})
target_link_libraries(${KEYFILE_DEMO_NAME} BSWInfra)
install(TARGETS ${KEYFILE_DEMO_NAME} RUNTIME DESTINATION bin)

# Logger Demo
set(LOGGER_DEMO_NAME logger_demo)
set(LOGGER_DEMO_SRC logger_demo.cpp)
add_executable(${LOGGER_DEMO_NAME} ${LOGGER_DEMO_SRC})
target_link_libraries(${LOGGER_DEMO_NAME} BSWInfra)
install(TARGETS ${LOGGER_DEMO_NAME} RUNTIME DESTINATION bin)

# Events Demo
set(EVENTS_DEMO_NAME events_demo)
set(EVENTS_DEMO_SRC events_demo.cpp)
add_executable(${EVENTS_DEMO_NAME} ${EVENTS_DEMO_SRC})
target_link_libraries(${EVENTS_DEMO_NAME} BSWInfra)
install(TARGETS ${EVENTS_DEMO_NAME} RUNTIME DESTINATION bin)
