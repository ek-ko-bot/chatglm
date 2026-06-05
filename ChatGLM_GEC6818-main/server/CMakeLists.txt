set(SERVER_SOURCES
    main.cpp
    config/ConfigManager.cpp
    network/TcpServer.cpp
    network/ClientHandler.cpp
    asr/SpeechRecognizer.cpp
    ai/DeepSeekClient.cpp
)

set(SERVER_HEADERS
    config/ConfigManager.h
    network/TcpServer.h
    network/ClientHandler.h
    asr/SpeechRecognizer.h
    ai/DeepSeekClient.h
)

add_executable(voice_server ${SERVER_SOURCES} ${SERVER_HEADERS})

target_include_directories(voice_server PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include  # Qt WebSockets headers (fallback)
)

# Prefer system Qt5WebSockets to avoid ABI incompatibility with vendored binary
find_package(Qt5WebSockets QUIET)
if(Qt5WebSockets_FOUND)
    message(STATUS "Using system Qt5WebSockets")
    target_link_libraries(voice_server PRIVATE
        voice_common
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::Core
        Qt5::WebSockets
    )
else()
    set(WS_LIB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lib")
    message(WARNING "Qt5WebSockets not found in system — falling back to vendored binary at ${WS_LIB_DIR}")
    target_link_libraries(voice_server PRIVATE
        voice_common
        Qt${QT_VERSION_MAJOR}::Network
        Qt${QT_VERSION_MAJOR}::Core
        ${WS_LIB_DIR}/libQt5WebSockets.so
    )
    set_target_properties(voice_server PROPERTIES
        BUILD_RPATH "${WS_LIB_DIR}"
    )
    install(FILES "${WS_LIB_DIR}/libQt5WebSockets.so.5.15.13"
                  "${WS_LIB_DIR}/libQt5WebSockets.so.5"
                  "${WS_LIB_DIR}/libQt5WebSockets.so"
            DESTINATION lib)
endif()

target_compile_definitions(voice_server PRIVATE QT_WEBSOCKETS_LIB)

install(TARGETS voice_server DESTINATION bin)
install(FILES ../config/server_config.json.example
        DESTINATION etc/voice_assistant
        RENAME server_config.json)
