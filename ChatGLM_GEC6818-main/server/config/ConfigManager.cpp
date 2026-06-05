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

    QJsonObject net = obj["network"].toObject();
    if (!net.isEmpty()) {
        m_bindAddress = net["bind_address"].toString(m_bindAddress);
        m_listenPort  = static_cast<quint16>(net["listen_port"].toInt(m_listenPort));
        m_maxClients  = net["max_clients"].toInt(m_maxClients);
    }

    QJsonObject ifly = obj["iflytek"].toObject();
    if (!ifly.isEmpty()) {
        m_iflytekAppId     = ifly["app_id"].toString(m_iflytekAppId);
        m_iflytekApiKey    = ifly["api_key"].toString();
        m_iflytekApiSecret = ifly["api_secret"].toString();
    }

    QJsonObject ds = obj["deepseek"].toObject();
    if (!ds.isEmpty()) {
        m_deepseekApiKey = ds["api_key"].toString(m_deepseekApiKey);
        m_deepseekModel  = ds["model"].toString(m_deepseekModel);
    }

    qDebug() << "Server config loaded from" << filePath;
    return true;
}

bool ConfigManager::save(const QString& filePath) const
{
    QJsonObject obj;

    QJsonObject net;
    net["bind_address"] = m_bindAddress;
    net["listen_port"]  = m_listenPort;
    net["max_clients"]  = m_maxClients;
    obj["network"] = net;

    QJsonObject ifly;
    ifly["app_id"]     = m_iflytekAppId;
    ifly["api_key"]    = m_iflytekApiKey;
    ifly["api_secret"] = m_iflytekApiSecret;
    obj["iflytek"] = ifly;

    QJsonObject ds;
    ds["api_key"] = m_deepseekApiKey;
    ds["model"]   = m_deepseekModel;
    obj["deepseek"] = ds;

    QFile f(filePath);
    if (!f.open(QIODevice::WriteOnly))
        return false;

    f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    f.close();
    return true;
}
