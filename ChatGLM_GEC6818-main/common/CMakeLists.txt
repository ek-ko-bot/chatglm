set(COMMON_SOURCES
    Protocol.cpp
)

set(COMMON_HEADERS
    Protocol.h
    MessageTypes.h
)

add_library(voice_common STATIC ${COMMON_SOURCES} ${COMMON_HEADERS})
target_include_directories(voice_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(QT_VERSION_MAJOR EQUAL 6)
    target_link_libraries(voice_common PUBLIC Qt6::Core)
else()
    target_link_libraries(voice_common PUBLIC Qt5::Core)
endif()
