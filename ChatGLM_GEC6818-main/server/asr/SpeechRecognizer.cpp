#include "SpeechRecognizer.h"

#include <QtWebSockets/qwebsocket.h>
#include <QtWebSockets/qwebsocketprotocol.h>
#include <QAbstractSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QMessageAuthenticationCode>
#include <QDateTime>
#include <QLocale>
#include <QDebug>
#include <QUrlQuery>

// ---------------------------------------------------------------------------
// RAII: construction
// ---------------------------------------------------------------------------
SpeechRecognizer::SpeechRecognizer(const QString& appId,
                                   const QString& apiKey,
                                   const QString& apiSecret,
                                   QObject* parent)
    : QObject(parent)
    , m_appId(appId)
    , m_apiKey(apiKey)
    , m_apiSecret(apiSecret)
{
    m_timeout.setSingleShot(true);
    connect(&m_timeout, &QTimer::timeout,
            this, [this]() { finishWithError("ASR WebSocket timeout"); });
}

SpeechRecognizer::~SpeechRecognizer()
{
    if (m_webSocket) {
        m_webSocket->close();
        m_webSocket->deleteLater();
    }
}

// ---------------------------------------------------------------------------
// Public API — async, returns immediately
// ---------------------------------------------------------------------------
void SpeechRecognizer::recognize(const QByteArray& wavData)
{
    m_result.clear();
    m_offset = 0;
    m_lastError.clear();

    m_pcmData = extractPcm(wavData);
    if (m_pcmData.isEmpty()) {
        finishWithError("Empty audio data after WAV parsing");
        return;
    }

    QUrl url = buildAuthUrl();
    qDebug() << "ASR connecting to iat.xfyun.cn...";

    // Create a fresh socket per request (true RAII — no global state)
    if (m_webSocket) {
        m_webSocket->deleteLater();
    }
    m_webSocket = new QWebSocket(QString(), QWebSocketProtocol::VersionLatest, this);

    connect(m_webSocket, &QWebSocket::connected,
            this, &SpeechRecognizer::onConnected);
    connect(m_webSocket, &QWebSocket::textMessageReceived,
            this, &SpeechRecognizer::onTextMessageReceived);
    connect(m_webSocket, QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error),
            this, [this]() { onError(); });

    m_webSocket->open(url);
    m_timeout.start(TIMEOUT_MS);
}

// ---------------------------------------------------------------------------
// WebSocket callbacks
// ---------------------------------------------------------------------------
void SpeechRecognizer::onConnected()
{
    qDebug() << "ASR WebSocket connected, pushing frames...";
    sendFirstFrame();
    // Immediately start streaming audio — don't wait for server ack
    sendNextChunk();
}

void SpeechRecognizer::onTextMessageReceived(const QString& message)
{
    m_timeout.start(TIMEOUT_MS); // reset timer on each response

    qDebug() << "ASR response:" << message.left(200);

    QJsonObject obj = QJsonDocument::fromJson(message.toUtf8()).object();
    int code = obj["code"].toInt(-1);
    if (code != 0) {
        finishWithError(obj["message"].toString("ASR API error"));
        return;
    }

    QJsonObject data   = obj["data"].toObject();
    int         status = data["status"].toInt(-1);

    // Accumulate text from result.ws[].cw[].w
    QJsonObject result = data["result"].toObject();
    QJsonArray  ws     = result["ws"].toArray();
    for (const auto& wsv : ws) {
        QJsonArray cw = wsv.toObject()["cw"].toArray();
        for (const auto& cv : cw) {
            m_result += cv.toObject()["w"].toString();
        }
    }

    // Status 2: final result — recognition complete
    if (status == 2) {
        qDebug() << "ASR final result:" << m_result;
        m_webSocket->close();
        m_timeout.stop();
        emit recognitionComplete(m_result);
    }
}

void SpeechRecognizer::onError()
{
    finishWithError(m_webSocket->errorString());
}

// ---------------------------------------------------------------------------
// Audio frame helpers
// ---------------------------------------------------------------------------
void SpeechRecognizer::sendFirstFrame()
{
    QJsonObject common;
    common["app_id"] = m_appId;

    QJsonObject business;
    business["language"] = "zh_cn";
    business["domain"]   = "iat";
    business["accent"]   = "mandarin";
    business["vad_eos"]  = 10000;
    business["dwa"]      = "wpgs";
    business["ptt"]      = 0;

    QJsonObject data;
    data["status"]   = 0;
    data["format"]   = QString("audio/L16;rate=%1").arg(SAMPLE_RATE);
    data["encoding"] = "raw";
    data["audio"]    = "";

    QJsonObject frame;
    frame["common"]   = common;
    frame["business"] = business;
    frame["data"]     = data;

    m_webSocket->sendTextMessage(
        QJsonDocument(frame).toJson(QJsonDocument::Compact));
}

void SpeechRecognizer::sendNextChunk()
{
    // Send all remaining audio chunks (sendTextMessage is non-blocking)
    while (m_offset < m_pcmData.size()) {
        int len = qMin(CHUNK_SIZE, m_pcmData.size() - m_offset);
        QByteArray chunk = m_pcmData.mid(m_offset, len);
        m_offset += len;

        QJsonObject data;
        data["status"]   = 1;
        data["format"]   = QString("audio/L16;rate=%1").arg(SAMPLE_RATE);
        data["encoding"] = "raw";
        data["audio"]    = QString::fromLatin1(chunk.toBase64());

        QJsonObject frame;
        frame["data"] = data;

        m_webSocket->sendTextMessage(
            QJsonDocument(frame).toJson(QJsonDocument::Compact));
    }

    sendLastFrame();
}

void SpeechRecognizer::sendLastFrame()
{
    QJsonObject data;
    data["status"]   = 2;
    data["format"]   = QString("audio/L16;rate=%1").arg(SAMPLE_RATE);
    data["encoding"] = "raw";
    data["audio"]    = "";

    QJsonObject frame;
    frame["data"] = data;

    m_webSocket->sendTextMessage(
        QJsonDocument(frame).toJson(QJsonDocument::Compact));

    qDebug() << "ASR last frame sent, waiting for final result...";
}

// ---------------------------------------------------------------------------
// WAV → PCM extraction
// ---------------------------------------------------------------------------
QByteArray SpeechRecognizer::extractPcm(const QByteArray& wavData)
{
    // WAV header: scan for "data" chunk marker
    int idx = wavData.indexOf("data");
    if (idx < 0 || idx + 8 > wavData.size()) {
        // Not a valid RIFF/WAV — assume raw PCM
        return wavData;
    }
    // Skip "data" (4) + size field (4) = 8 bytes
    int pcmOffset = idx + 8;
    return wavData.mid(pcmOffset);
}

// ---------------------------------------------------------------------------
// iFlytek WebSocket v2 authentication (HMAC-SHA256)
// ---------------------------------------------------------------------------
QUrl SpeechRecognizer::buildAuthUrl()
{
    const QString host  = "iat-api.xfyun.cn";
    const QString path  = "/v2/iat";
    const QString date  = rfc1123Date();

    // Signing string
    QString signStr = QString("host: %1\ndate: %2\nGET %3 HTTP/1.1")
                          .arg(host, date, path);

    QByteArray sig = hmacSha256(m_apiSecret.toUtf8(), signStr.toUtf8());

    // Authorization origin string
    QString authOrigin = QString(
        "api_key=\"%1\", algorithm=\"hmac-sha256\", "
        "headers=\"host date request-line\", signature=\"%2\"")
        .arg(m_apiKey, QString::fromLatin1(sig));

    QString authEncoded = QString::fromLatin1(authOrigin.toUtf8().toBase64());

    QUrl url;
    url.setScheme("wss");
    url.setHost(host);
    url.setPath(path);

    QUrlQuery query;
    query.addQueryItem("authorization", authEncoded);
    query.addQueryItem("host", host);
    query.addQueryItem("date", date);
    url.setQuery(query);

    return url;
}

QString SpeechRecognizer::rfc1123Date()
{
    QDateTime now = QDateTime::currentDateTimeUtc();
    QLocale en(QLocale::English, QLocale::UnitedStates);
    return en.toString(now, "ddd, dd MMM yyyy hh:mm:ss") + " GMT";
}

QByteArray SpeechRecognizer::hmacSha256(const QByteArray& key,
                                        const QByteArray& data)
{
    return QMessageAuthenticationCode::hash(
        data, key, QCryptographicHash::Sha256).toBase64();
}

// ---------------------------------------------------------------------------
// Error path
// ---------------------------------------------------------------------------
void SpeechRecognizer::finishWithError(const QString& error)
{
    m_lastError = error;
    m_timeout.stop();
    if (m_webSocket && m_webSocket->state() != QAbstractSocket::UnconnectedState) {
        m_webSocket->close();
    }
    qWarning() << "ASR error:" << error;
    emit recognitionError(error);
}
