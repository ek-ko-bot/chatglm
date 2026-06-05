#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QByteArray>
#include <QJsonObject>
#include <memory>

class SpeechRecognizer;
class DeepSeekClient;

class ClientHandler : public QObject {
    Q_OBJECT
public:
    ClientHandler(const QString& iflytekAppId,
                  const QString& iflytekApiKey,
                  const QString& iflytekApiSecret,
                  const QString& deepseekApiKey,
                  const QString& deepseekModel,
                  QObject* parent = nullptr);
    ~ClientHandler() override;

    void setSocketDescriptor(qintptr socketDescriptor);

signals:
    void finished();

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    void handleVoiceRequest(const QJsonObject& msg);
    void handleChatRequest(const QJsonObject& msg);
    void sendJsonResponse(const QJsonObject& msg);

    QTcpSocket*        m_socket       = nullptr;
    SpeechRecognizer*  m_recognizer   = nullptr;
    DeepSeekClient*    m_deepseek     = nullptr;
    QByteArray         m_readBuffer;
    quint32            m_expectedLength = 0;
    bool               m_lengthRead     = false;
};
