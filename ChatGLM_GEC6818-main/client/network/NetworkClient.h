#pragma once

#include <QObject>
#include <QTcpSocket>
#include <QByteArray>
#include <QJsonObject>

class NetworkClient : public QObject {
    Q_OBJECT
public:
    explicit NetworkClient(QObject* parent = nullptr);
    ~NetworkClient() override;

public slots:
    void connectToServer(const QString& host, quint16 port);
    void disconnectFromServer();
    void sendJsonMessage(const QJsonObject& message);

signals:
    void connected();
    void disconnected();
    void messageReceived(const QJsonObject& message);
    void connectionError(const QString& errorString);

private slots:
    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void ensureSocket();

    QTcpSocket* m_socket       = nullptr;
    QByteArray  m_readBuffer;
    quint32     m_expectedLength = 0;
    bool        m_lengthRead     = false;
};
