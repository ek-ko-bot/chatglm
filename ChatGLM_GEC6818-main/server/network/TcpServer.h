#pragma once

#include <QTcpServer>
#include <QThreadPool>

class ClientHandler;

class TcpServer : public QTcpServer {
    Q_OBJECT
public:
    TcpServer(const QString& iflytekAppId,
              const QString& iflytekApiKey,
              const QString& iflytekApiSecret,
              const QString& deepseekApiKey,
              const QString& deepseekModel,
              QObject* parent = nullptr);
    ~TcpServer() override;

    bool startServer(const QString& address, quint16 port);
    void stopServer();

signals:
    void serverStarted(quint16 port);
    void serverError(const QString& error);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private:
    QString m_iflytekAppId;
    QString m_iflytekApiKey;
    QString m_iflytekApiSecret;
    QString m_deepseekApiKey;
    QString m_deepseekModel;
    QThreadPool* m_threadPool;
};
