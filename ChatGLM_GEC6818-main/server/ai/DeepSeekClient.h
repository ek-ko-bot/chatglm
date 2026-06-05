#pragma once

#include <QObject>
#include <QString>

class QNetworkAccessManager;
class QNetworkReply;

class DeepSeekClient : public QObject {
    Q_OBJECT
public:
    explicit DeepSeekClient(QObject* parent = nullptr);
    ~DeepSeekClient() override;

    void setApiKey(const QString& key)  { m_apiKey = key; }
    void setModel(const QString& model) { m_model = model; }
    QString model() const               { return m_model; }

public slots:
    void sendChatRequest(const QString& question);

signals:
    void responseReceived(const QString& answer);
    void errorOccurred(const QString& errorMessage);

private slots:
    void onReplyFinished(QNetworkReply* reply);

private:
    static QString cleanEmoticons(const QString& text);
    static QString parseDeepSeekResponse(const QByteArray& jsonData);

    QNetworkAccessManager* m_nam = nullptr;
    QString m_apiKey;
    QString m_model = "deepseek-chat";
};
