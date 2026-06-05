#include "ClientHandler.h"
#include "../asr/SpeechRecognizer.h"
#include "../ai/DeepSeekClient.h"
#include "../../common/MessageTypes.h"
#include "../../common/Protocol.h"

#include <QDataStream>
#include <QJsonDocument>
#include <QEventLoop>
#include <QTimer>
#include <QDebug>

ClientHandler::ClientHandler(const QString& iflytekAppId,
                             const QString& iflytekApiKey,
                             const QString& iflytekApiSecret,
                             const QString& deepseekApiKey,
                             const QString& deepseekModel,
                             QObject* parent)
    : QObject(parent)
{
    m_socket = new QTcpSocket(this);

    m_recognizer = new SpeechRecognizer(iflytekAppId, iflytekApiKey,
                                        iflytekApiSecret, this);

    m_deepseek = new DeepSeekClient(this);
    m_deepseek->setApiKey(deepseekApiKey);
    m_deepseek->setModel(deepseekModel);
}

ClientHandler::~ClientHandler()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->disconnectFromHost();
    }
}

void ClientHandler::setSocketDescriptor(qintptr socketDescriptor)
{
    if (!m_socket->setSocketDescriptor(socketDescriptor)) {
        qWarning() << "Failed to set socket descriptor";
        emit finished();
        return;
    }

    connect(m_socket, &QTcpSocket::readyRead,
            this, &ClientHandler::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &ClientHandler::onDisconnected);

    qDebug() << "Client connected:" << socketDescriptor;
}

void ClientHandler::onReadyRead()
{
    m_readBuffer.append(m_socket->readAll());

    while (true) {
        if (!m_lengthRead) {
            if (static_cast<quint32>(m_readBuffer.size()) < sizeof(quint32))
                return;

            QDataStream stream(m_readBuffer.left(sizeof(quint32)));
            stream.setByteOrder(QDataStream::BigEndian);
            stream >> m_expectedLength;
            m_readBuffer.remove(0, sizeof(quint32));
            m_lengthRead = true;
        }

        if (static_cast<quint32>(m_readBuffer.size()) < m_expectedLength)
            return;

        QByteArray payload = m_readBuffer.left(m_expectedLength);
        m_readBuffer.remove(0, m_expectedLength);
        m_lengthRead = false;

        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
        if (err.error != QJsonParseError::NoError || !doc.isObject()) {
            qWarning() << "Malformed JSON from client";
            continue;
        }

        QJsonObject obj = doc.object();
        QString type = obj["type"].toString();

        if (type == "VoiceRequest") {
            handleVoiceRequest(obj);
        } else if (type == "ChatRequest") {
            handleChatRequest(obj);
        } else {
            qWarning() << "Unknown request type:" << type;
        }
    }
}

void ClientHandler::onDisconnected()
{
    qDebug() << "Client disconnected";
    emit finished();
}

void ClientHandler::handleVoiceRequest(const QJsonObject& msg)
{
    auto req = Protocol::deserialize(msg);
    auto* voiceReq = dynamic_cast<Protocol::VoiceRequestMessage*>(req.get());

    if (!voiceReq) {
        qWarning() << "Invalid voice request";
        return;
    }

    // SpeechRecognizer is async (WebSocket) — block with QEventLoop
    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);

    QString text;
    QString error;

    connect(m_recognizer, &SpeechRecognizer::recognitionComplete,
            &loop, [&](const QString& t) {
        text = t;
        loop.quit();
    });
    connect(m_recognizer, &SpeechRecognizer::recognitionError,
            &loop, [&](const QString& e) {
        error = e;
        loop.quit();
    });
    connect(&timeout, &QTimer::timeout,
            &loop, [&]() {
        error = "ASR request timeout";
        loop.quit();
    });

    timeout.start(15000);
    m_recognizer->recognize(voiceReq->audioData);
    loop.exec();

    Protocol::VoiceResponseMessage resp;
    resp.type      = Protocol::MessageType::VoiceResponse;
    resp.requestId = msg["request_id"].toString();
    resp.success   = error.isEmpty();
    resp.recognizedText = text;
    resp.errorMessage   = error.isEmpty() ? m_recognizer->lastError() : error;

    sendJsonResponse(Protocol::serialize(resp));
}

void ClientHandler::handleChatRequest(const QJsonObject& msg)
{
    auto req = Protocol::deserialize(msg);
    auto* chatReq = dynamic_cast<Protocol::ChatRequestMessage*>(req.get());

    if (!chatReq) {
        qWarning() << "Invalid chat request";
        return;
    }

    QEventLoop loop;
    QTimer timeout;
    timeout.setSingleShot(true);

    QString answer;
    QString error;

    connect(m_deepseek, &DeepSeekClient::responseReceived,
            &loop, [&](const QString& a) {
        answer = a;
        loop.quit();
    });
    connect(m_deepseek, &DeepSeekClient::errorOccurred,
            &loop, [&](const QString& e) {
        error = e;
        loop.quit();
    });
    connect(&timeout, &QTimer::timeout,
            &loop, [&]() {
        error = "DeepSeek API timeout";
        loop.quit();
    });

    timeout.start(30000);  // 30s timeout
    m_deepseek->sendChatRequest(chatReq->question);
    loop.exec();

    Protocol::ChatResponseMessage resp;
    resp.type      = Protocol::MessageType::ChatResponse;
    resp.requestId = msg["request_id"].toString();
    resp.success   = error.isEmpty();
    resp.answer    = answer;
    resp.errorMessage = error;

    sendJsonResponse(Protocol::serialize(resp));
}

void ClientHandler::sendJsonResponse(const QJsonObject& msg)
{
    QByteArray payload = QJsonDocument(msg).toJson(QJsonDocument::Compact);

    QByteArray frame;
    QDataStream stream(&frame, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << static_cast<quint32>(payload.size());
    frame.append(payload);

    m_socket->write(frame);
    m_socket->flush();
}
