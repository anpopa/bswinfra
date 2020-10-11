include_directories(${CMAKE_SOURCE_DIR}/source)

# KeyFile Demo
set(KEYFILE_DEMO_NAME keyfile_demo)
set(KEYFILE_DEMO_SRC
		keyfile_demo.cpp
        ../source/KeyFile.cpp
	)

add_executable(${KEYFILE_DEMO_NAME} ${KEYFILE_DEMO_SRC})
target_link_libraries(${KEYFILE_DEMO_NAME} ${LIBS})

install(TARGETS ${KEYFILE_DEMO_NAME} RUNTIME DESTINATION bin)

# Logger Demo
set(LOGGER_DEMO_NAME logger_demo)
set(LOGGER_DEMO_SRC
		logger_demo.cpp
		../source/Logger.cpp
	)

add_executable(${LOGGER_DEMO_NAME} ${LOGGER_DEMO_SRC})
target_link_libraries(${LOGGER_DEMO_NAME} ${LIBS})

install(TARGETS ${LOGGER_DEMO_NAME} RUNTIME DESTINATION bin)

# Events Demo
set(EVENTS_DEMO_NAME events_demo)
set(EVENTS_DEMO_SRC
		events_demo.cpp
		../source/Logger.cpp
		../source/UnixPath.cpp
		../source/Application.cpp
	)

if (${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
	set(EVENTS_DEMO_SRC
			../source/EPTimer.cpp
			../source/EPUserEvent.cpp
			../source/EPEventLoop.cpp
			../source/EPInotify.cpp
			../source/EPPollable.cpp
			${EVENTS_DEMO_SRC}
	)
else()
	set(EVENTS_DEMO_SRC
			../source/KQTimer.cpp
			../source/KQEventLoop.cpp
			../source/KQUserEvent.cpp
			../source/KQPathEvent.cpp
			${EVENTS_DEMO_SRC}
			)
endif()

add_executable(${EVENTS_DEMO_NAME} ${EVENTS_DEMO_SRC})
target_link_libraries(${EVENTS_DEMO_NAME} ${LIBS})

install(TARGETS ${EVENTS_DEMO_NAME} RUNTIME DESTINATION bin)
