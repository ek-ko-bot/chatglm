#pragma once

#include <QString>
#include <QByteArray>
#include <QJsonObject>
#include <memory>

namespace Protocol {

enum class MessageType : quint8 {
    VoiceRequest  = 0x01,
    VoiceResponse = 0x02,
    ChatRequest   = 0x03,
    ChatResponse  = 0x04,
    ErrorResponse = 0xFF
};

struct Message {
    MessageType type;
    QString     requestId;
    virtual ~Message() = default;
};

struct VoiceRequestMessage : public Message {
    QByteArray audioData;    // raw WAV, base64-encoded in JSON
    QString    audioFormat = "wav";
    int        sampleRate  = 16000;
    int        channels    = 1;
    int        bitDepth    = 16;
};

struct VoiceResponseMessage : public Message {
    bool    success = false;
    QString recognizedText;
    QString errorMessage;
};

struct ChatRequestMessage : public Message {
    QString question;
};

struct ChatResponseMessage : public Message {
    bool    success = false;
    QString answer;
    QString errorMessage;
};

struct ErrorResponseMessage : public Message {
    int     errorCode = 0;
    QString errorMessage;
    QString detail;
};

} // namespace Protocol
