set(CLIENT_SOURCES
    main.cpp
    config/ConfigManager.cpp
    model/ChatHistoryModel.cpp
    network/NetworkClient.cpp
    audio/AudioRecorder.cpp
    ui/MainWindow.cpp
    ui/HistoryPage.cpp
)

set(CLIENT_HEADERS
    config/ConfigManager.h
    model/ChatHistoryModel.h
    network/NetworkClient.h
    audio/AudioRecorder.h
    ui/MainWindow.h
    ui/HistoryPage.h
)

add_executable(voice_client ${CLIENT_SOURCES} ${CLIENT_HEADERS})

target_include_directories(voice_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(voice_client PRIVATE
    voice_common
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
    Qt${QT_VERSION_MAJOR}::Network
)

install(FILES ../config/client_config.json.example
        DESTINATION etc/voice_assistant
        RENAME client_config.json)
install(TARGETS voice_client DESTINATION bin)
