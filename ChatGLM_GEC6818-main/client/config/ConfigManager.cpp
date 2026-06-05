#include "ConfigManager.h"
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

bool ConfigManager::load(const QString& filePath)
{
    QFile f(filePath);
    if (!f.open(QIODevice::ReadOnly))
        return false;

    QJsonObject obj = QJsonDocument::fromJson(f.readAll()).object();
    f.close();

    QJsonObject srv = obj["server"].toObject();
    if (!srv.isEmpty()) {
        m_serverHost = srv["host"].toString(m_serverHost);
        m_serverPort = static_cast<quint16>(srv["port"].toInt(m_serverPort));
    }

    QJsonObject aud = obj["audio"].toObject();
    if (!aud.isEmpty()) {
        m_recordDurationMs = aud["record_duration_ms"].toInt(m_recordDurationMs);
        m_audioSampleRate  = aud["sample_rate"].toInt(m_audioSampleRate);
    }

    QJsonObject db = obj["database"].toObject();
    if (!db.isEmpty()) {
        m_dbPath = db["path"].toString(m_dbPath);
    }

    qDebug() << "Config loaded from" << filePath;
    return true;
}

bool ConfigManager::save(const QString& filePath) const
{
    QJsonObject obj;

    QJsonObject srv;
    srv["host"] = m_serverHost;
    srv["port"] = m_serverPort;
    obj["server"] = srv;

    QJsonObject aud;
    aud["record_duration_ms"] = m_recordDurationMs;
    aud["sample_rate"]        = m_audioSampleRate;
    obj["audio"] = aud;

    QJsonObject db;
    db["path"] = m_dbPath;
    obj["database"] = db;

    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly))
        return false;

    f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    f.close();
    return true;
}
