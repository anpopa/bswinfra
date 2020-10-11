set(LIB_NAME ro.fxdata.bswinfra)
set(LIB_SRC
		Application.cpp
        UnixPath.cpp
        KeyFile.cpp
		Logger.cpp)

if (${CMAKE_SYSTEM_NAME} STREQUAL "Linux")
	set(LIB_SRC
		EPEventLoop.cpp
		EPTimer.cpp
		EPUserEvent.cpp
		EPInotify.cpp
		EPPollable.cpp
		${LIB_SRC})
else()
	set(LIB_SRC
		KQTimer.cpp
		KQEventLoop.cpp
		KQUserEvent.cpp
		KQPathEvent.cpp
		KQPollable.cpp
		${LIB_SRC})
endif()

add_library(${LIB_NAME} SHARED ${LIB_SRC})

install(TARGETS ${LIB_NAME} LIBRARY DESTINATION lib)
