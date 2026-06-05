#pragma once

#include "MessageTypes.h"
#include <QJsonObject>
#include <QByteArray>
#include <memory>

namespace Protocol {

QJsonObject serialize(const Message& msg);
std::unique_ptr<Message> deserialize(const QJsonObject& obj);

// Length-prefix framing: 4-byte big-endian uint32 + JSON payload
QByteArray packMessage(const Message& msg);
std::unique_ptr<Message> unpackMessage(const QByteArray& jsonPayload);

} // namespace Protocol
