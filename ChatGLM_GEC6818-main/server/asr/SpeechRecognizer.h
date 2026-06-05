#pragma once

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QUrl>
#include <QTimer>

class QWebSocket;

class SpeechRecognizer : public QObject {
    Q_OBJECT
public:
    explicit SpeechRecognizer(const QString& appId,
                              const QString& apiKey,
                              const QString& apiSecret,
                              QObject* parent = nullptr);
    ~SpeechRecognizer() override;

    void recognize(const QByteArray& wavData);
    QString lastError() const { return m_lastError; }

signals:
    void recognitionComplete(const QString& text);
    void recognitionError(const QString& error);

private slots:
    void onConnected();
    void onTextMessageReceived(const QString& message);
    void onError();

private:
    void sendFirstFrame();
    void sendNextChunk();
    void sendLastFrame();
    void finishWithError(const QString& error);

    QByteArray extractPcm(const QByteArray& wavData);
    QUrl buildAuthUrl();
    static QString rfc1123Date();
    QByteArray hmacSha256(const QByteArray& key, const QByteArray& data);

    QWebSocket* m_webSocket = nullptr;
    QTimer      m_timeout;

    QString m_appId;
    QString m_apiKey;
    QString m_apiSecret;
    QString m_lastError;

    QByteArray m_pcmData;
    int        m_offset = 0;
    QString    m_result;

    static constexpr int CHUNK_SIZE    = 1280; // 40ms PCM at 16kHz/16bit/mono
    static constexpr int TIMEOUT_MS    = 10000;
    static constexpr int SAMPLE_RATE   = 16000;
};
