#pragma once

#include <QString>

class ConfigManager {
public:
    bool load(const QString& filePath);
    bool save(const QString& filePath) const;

    QString serverHost()     const { return m_serverHost; }
    quint16 serverPort()     const { return m_serverPort; }
    int     recordDurationMs()  const { return m_recordDurationMs; }
    int     audioSampleRate()   const { return m_audioSampleRate; }
    QString dbPath()         const { return m_dbPath; }

    void setServerHost(const QString& v)     { m_serverHost = v; }
    void setServerPort(quint16 v)            { m_serverPort = v; }
    void setRecordDurationMs(int v)          { m_recordDurationMs = v; }
    void setAudioSampleRate(int v)           { m_audioSampleRate = v; }

private:
    QString m_serverHost       = "192.168.46.103";
    quint16 m_serverPort       = 1234;
    int     m_recordDurationMs = 3000;
    int     m_audioSampleRate  = 16000;
    QString m_dbPath           = "chat_history.db";
};
