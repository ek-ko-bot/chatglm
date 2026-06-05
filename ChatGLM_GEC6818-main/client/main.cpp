#include <QApplication>
#include <QThread>
#include <QDebug>

#include "config/ConfigManager.h"
#include "model/ChatHistoryModel.h"
#include "network/NetworkClient.h"
#include "audio/AudioRecorder.h"
#include "ui/MainWindow.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("VoiceAssistant");

    // Load configuration from current working directory
    ConfigManager config;
    if (!config.load("client_config.json")) {
        qWarning() << "No client_config.json found, using defaults";
    }

    // Create model (main thread)
    ChatHistoryModel model;
    if (!model.initialize(config.dbPath())) {
        qCritical() << "Failed to initialize database";
        return 1;
    }

    // Create audio recorder (main thread, uses QProcess)
    AudioRecorder recorder;
    recorder.setSampleRate(config.audioSampleRate());
    recorder.setDuration(config.recordDurationMs());

    // Create network client in its own thread
    QThread networkThread;
    NetworkClient networkClient;
    networkClient.moveToThread(&networkThread);
    networkThread.start();

    // Create main window
    MainWindow window(&model, &networkClient, &networkThread, &recorder);
    window.show();

    // Initiate connection from network thread
    window.startNetwork(config.serverHost(), config.serverPort());

    int ret = app.exec();

    // Cleanup
    networkThread.quit();
    networkThread.wait();

    return ret;
}
