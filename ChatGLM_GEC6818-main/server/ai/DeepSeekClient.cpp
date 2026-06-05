#include "DeepSeekClient.h"
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QDebug>

DeepSeekClient::DeepSeekClient(QObject* parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{
}

DeepSeekClient::~DeepSeekClient() {}

void DeepSeekClient::sendChatRequest(const QString& question)
{
    QNetworkRequest request(QUrl("https://api.deepseek.com/v1/chat/completions"));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization",
        QString("Bearer %1").arg(m_apiKey).toUtf8());

    QJsonObject body;
    body["model"]       = m_model;
    body["max_tokens"]  = 400;
    body["temperature"] = 0.95;
    body["top_p"]       = 0.7;

    QJsonArray messages;

    QJsonObject sysMsg;
    sysMsg["role"]    = "system";
    sysMsg["content"] = QStringLiteral(
        "你是一个乐于解答各种问题的助手，你的任务是为用户提供专业、准确、有见地的建议。");
    messages.append(sysMsg);

    QJsonObject userMsg;
    userMsg["role"]    = "user";
    userMsg["content"] = question;
    messages.append(userMsg);

    body["messages"] = messages;

    QByteArray payload = QJsonDocument(body).toJson(QJsonDocument::Compact);
    qDebug() << "DeepSeek request for:" << question.left(50);

    QNetworkReply* reply = m_nam->post(request, payload);
    connect(reply, &QNetworkReply::finished,
            this,  [this, reply]() { onReplyFinished(reply); });
}

void DeepSeekClient::onReplyFinished(QNetworkReply* reply)
{
    reply->deleteLater();

    if (reply->error() != QNetworkReply::NoError) {
        emit errorOccurred(reply->errorString());
        return;
    }

    QByteArray data = reply->readAll();
    QString answer = parseDeepSeekResponse(data);

    if (answer.isEmpty()) {
        emit errorOccurred("Empty response from DeepSeek API");
    } else {
        emit responseReceived(answer);
    }
}

QString DeepSeekClient::parseDeepSeekResponse(const QByteArray& jsonData)
{
    QJsonObject obj = QJsonDocument::fromJson(jsonData).object();
    QJsonArray choices = obj["choices"].toArray();

    if (choices.isEmpty()) {
        qWarning() << "DeepSeek returned no choices";
        return {};
    }

    QJsonObject firstChoice = choices[0].toObject();
    QJsonObject message = firstChoice["message"].toObject();
    QString content = message["content"].toString();

    // Match original AI.py behavior: strip \n escapes and emojis
    content.replace("\\n", "");
    content = cleanEmoticons(content);

    return content.trimmed();
}

QString DeepSeekClient::cleanEmoticons(const QString& text)
{
    // Ported from AI.py regex — remove emoji ranges
    static const QRegularExpression emojiRegex(
        "[\\x{1F600}-\\x{1F64F}]"   // Emoticons
        "|[\\x{1F300}-\\x{1F5FF}]"  // Symbols & Pictographs
        "|[\\x{1F680}-\\x{1F6FF}]"  // Transport & Map Symbols
        "|[\\x{1F700}-\\x{1F77F}]"  // Alchemical Symbols
        "|[\\x{1F780}-\\x{1F7FF}]"  // Geometric Shapes Extended
        "|[\\x{1F800}-\\x{1F8FF}]"  // Supplemental Arrows-C
        "|[\\x{1F900}-\\x{1F9FF}]"  // Supplemental Symbols and Pictographs
        "|[\\x{1FA00}-\\x{1FA6F}]"  // Chess Symbols
        "|[\\x{1FA70}-\\x{1FAFF}]"  // Symbols and Pictographs Extended-A
        "|[\\x{2702}-\\x{27B0}]"    // Dingbats
        "|[\\x{1F1E0}-\\x{1F1FF}]"  // Flags (iOS)
    );

    QString result = text;
    result.remove(emojiRegex);
    return result;
}
