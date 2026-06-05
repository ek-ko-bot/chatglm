#include <QCoreApplication>
#include <QDebug>

#include "config/ConfigManager.h"
#include "network/TcpServer.h"

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("VoiceServer");

    // Load configuration from current working directory
    ConfigManager config;
    if (!config.load("server_config.json")) {
        qWarning() << "No server_config.json found in current directory, using defaults";
    }

    if (config.deepseekApiKey().isEmpty()) {
        qCritical() << "DeepSeek API key not configured. Set deepseek.api_key in server_config.json";
        return 1;
    }

    // Start server
    TcpServer server(
        config.iflytekAppId(),
        config.iflytekApiKey(),
        config.iflytekApiSecret(),
        config.deepseekApiKey(),
        config.deepseekModel()
    );

    QObject::connect(&server, &TcpServer::serverError,
                     &app, [&](const QString& err) {
        qCritical() << err;
        app.exit(1);
    });

    if (!server.startServer(config.bindAddress(), config.listenPort())) {
        return 1;
    }

    qDebug() << "Voice Server running. Press Ctrl+C to stop.";
    return app.exec();
}
