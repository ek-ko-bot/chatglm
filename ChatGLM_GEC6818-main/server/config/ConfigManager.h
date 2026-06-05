#pragma once

#include <QString>

class ConfigManager {
public:
    bool load(const QString& filePath);
    bool save(const QString& filePath) const;

    QString bindAddress()       const { return m_bindAddress; }
    quint16 listenPort()        const { return m_listenPort; }
    QString iflytekAppId()      const { return m_iflytekAppId; }
    QString iflytekApiKey()     const { return m_iflytekApiKey; }
    QString iflytekApiSecret()  const { return m_iflytekApiSecret; }
    QString deepseekApiKey()    const { return m_deepseekApiKey; }
    QString deepseekModel()     const { return m_deepseekModel; }
    int     maxClients()        const { return m_maxClients; }

    void setBindAddress(const QString& v)       { m_bindAddress = v; }
    void setListenPort(quint16 v)               { m_listenPort = v; }
    void setIflytekAppId(const QString& v)      { m_iflytekAppId = v; }
    void setIflytekApiKey(const QString& v)     { m_iflytekApiKey = v; }
    void setIflytekApiSecret(const QString& v)  { m_iflytekApiSecret = v; }
    void setDeepseekApiKey(const QString& v)    { m_deepseekApiKey = v; }
    void setDeepseekModel(const QString& v)     { m_deepseekModel = v; }
    void setMaxClients(int v)                   { m_maxClients = v; }

private:
    QString m_bindAddress      = "0.0.0.0";
    quint16 m_listenPort       = 1234;
    QString m_iflytekAppId     = "24fe8644";
    QString m_iflytekApiKey;
    QString m_iflytekApiSecret;
    QString m_deepseekApiKey;
    QString m_deepseekModel    = "deepseek-chat";
    int     m_maxClients       = 10;
};
