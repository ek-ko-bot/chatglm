#include "Protocol.h"
#include <QJsonDocument>
#include <QDataStream>

namespace Protocol {

QByteArray packMessage(const Message& msg)
{
    QJsonObject obj = serialize(msg);
    QByteArray json = QJsonDocument(obj).toJson(QJsonDocument::Compact);

    QByteArray frame;
    QDataStream stream(&frame, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << static_cast<quint32>(json.size());
    frame.append(json);

    return frame;
}

std::unique_ptr<Message> unpackMessage(const QByteArray& jsonPayload)
{
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(jsonPayload, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return nullptr;
    }
    return deserialize(doc.object());
}

QJsonObject serialize(const Message& msg)
{
    QJsonObject obj;
    obj["request_id"] = msg.requestId;

    switch (msg.type) {
    case MessageType::VoiceRequest: {
        auto& m = static_cast<const VoiceRequestMessage&>(msg);
        obj["type"]         = "VoiceRequest";
        obj["audio_data"]   = QString::fromLatin1(m.audioData.toBase64());
        obj["audio_format"] = m.audioFormat;
        obj["sample_rate"]  = m.sampleRate;
        obj["channels"]     = m.channels;
        obj["bit_depth"]    = m.bitDepth;
        break;
    }
    case MessageType::VoiceResponse: {
        auto& m = static_cast<const VoiceResponseMessage&>(msg);
        obj["type"]            = "VoiceResponse";
        obj["success"]         = m.success;
        obj["recognized_text"] = m.recognizedText;
        obj["error_message"]   = m.errorMessage;
        break;
    }
    case MessageType::ChatRequest: {
        auto& m = static_cast<const ChatRequestMessage&>(msg);
        obj["type"]     = "ChatRequest";
        obj["question"] = m.question;
        break;
    }
    case MessageType::ChatResponse: {
        auto& m = static_cast<const ChatResponseMessage&>(msg);
        obj["type"]          = "ChatResponse";
        obj["success"]       = m.success;
        obj["answer"]        = m.answer;
        obj["error_message"] = m.errorMessage;
        break;
    }
    case MessageType::ErrorResponse: {
        auto& m = static_cast<const ErrorResponseMessage&>(msg);
        obj["type"]          = "ErrorResponse";
        obj["error_code"]    = m.errorCode;
        obj["error_message"] = m.errorMessage;
        obj["detail"]        = m.detail;
        break;
    }
    }
    return obj;
}

std::unique_ptr<Message> deserialize(const QJsonObject& obj)
{
    QString typeStr = obj["type"].toString();
    QString reqId   = obj["request_id"].toString();

    if (typeStr == "VoiceRequest") {
        auto m = std::make_unique<VoiceRequestMessage>();
        m->type      = MessageType::VoiceRequest;
        m->requestId = reqId;
        m->audioData  = QByteArray::fromBase64(
            obj["audio_data"].toString().toLatin1());
        m->audioFormat = obj["audio_format"].toString("wav");
        m->sampleRate  = obj["sample_rate"].toInt(16000);
        m->channels    = obj["channels"].toInt(1);
        m->bitDepth    = obj["bit_depth"].toInt(16);
        return m;
    }

    if (typeStr == "VoiceResponse") {
        auto m = std::make_unique<VoiceResponseMessage>();
        m->type      = MessageType::VoiceResponse;
        m->requestId = reqId;
        m->success        = obj["success"].toBool();
        m->recognizedText = obj["recognized_text"].toString();
        m->errorMessage   = obj["error_message"].toString();
        return m;
    }

    if (typeStr == "ChatRequest") {
        auto m = std::make_unique<ChatRequestMessage>();
        m->type      = MessageType::ChatRequest;
        m->requestId = reqId;
        m->question  = obj["question"].toString();
        return m;
    }

    if (typeStr == "ChatResponse") {
        auto m = std::make_unique<ChatResponseMessage>();
        m->type      = MessageType::ChatResponse;
        m->requestId = reqId;
        m->success       = obj["success"].toBool();
        m->answer        = obj["answer"].toString();
        m->errorMessage  = obj["error_message"].toString();
        return m;
    }

    if (typeStr == "ErrorResponse") {
        auto m = std::make_unique<ErrorResponseMessage>();
        m->type      = MessageType::ErrorResponse;
        m->requestId = reqId;
        m->errorCode    = obj["error_code"].toInt();
        m->errorMessage = obj["error_message"].toString();
        m->detail       = obj["detail"].toString();
        return m;
    }

    return nullptr;
}

} // namespace Protocol
