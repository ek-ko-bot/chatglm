#include "TcpServer.h"
#include "ClientHandler.h"
#include <QDebug>

TcpServer::TcpServer(const QString& iflytekAppId,
                     const QString& iflytekApiKey,
                     const QString& iflytekApiSecret,
                     const QString& deepseekApiKey,
                     const QString& deepseekModel,
                     QObject* parent)
    : QTcpServer(parent)
    , m_iflytekAppId(iflytekAppId)
    , m_iflytekApiKey(iflytekApiKey)
    , m_iflytekApiSecret(iflytekApiSecret)
    , m_deepseekApiKey(deepseekApiKey)
    , m_deepseekModel(deepseekModel)
    , m_threadPool(new QThreadPool(this))
{
    m_threadPool->setMaxThreadCount(10);
}

TcpServer::~TcpServer()
{
    stopServer();
}

bool TcpServer::startServer(const QString& address, quint16 port)
{
    if (!listen(QHostAddress(address), port)) {
        QString err = QString("Failed to listen: %1").arg(errorString());
        qCritical() << err;
        emit serverError(err);
        return false;
    }

    qDebug() << "Server listening on" << address << port;
    emit serverStarted(port);
    return true;
}

void TcpServer::stopServer()
{
    close();
    m_threadPool->waitForDone(5000);
    qDebug() << "Server stopped";
}

void TcpServer::incomingConnection(qintptr socketDescriptor)
{
    auto* handler = new ClientHandler(
        m_iflytekAppId,
        m_iflytekApiKey,
        m_iflytekApiSecret,
        m_deepseekApiKey,
        m_deepseekModel
    );
    handler->setSocketDescriptor(socketDescriptor);

    connect(handler, &ClientHandler::finished,
            handler, &QObject::deleteLater);

    qDebug() << "New client assigned, active threads:"
             << m_threadPool->activeThreadCount() + 1;
}
