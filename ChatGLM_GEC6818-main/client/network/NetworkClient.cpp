#include "NetworkClient.h"
#include <QDataStream>
#include <QJsonDocument>
#include <QDebug>

NetworkClient::NetworkClient(QObject* parent)
    : QObject(parent)
{
}

NetworkClient::~NetworkClient()
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->disconnectFromHost();
    }
}

void NetworkClient::ensureSocket()
{
    if (!m_socket) {
        m_socket = new QTcpSocket(this);
        connect(m_socket, &QTcpSocket::connected,
                this, &NetworkClient::onConnected);
        connect(m_socket, &QTcpSocket::disconnected,
                this, &NetworkClient::onDisconnected);
        connect(m_socket, &QTcpSocket::readyRead,
                this, &NetworkClient::onReadyRead);
        connect(m_socket, &QTcpSocket::errorOccurred,
                this, &NetworkClient::onSocketError);
    }
}

void NetworkClient::connectToServer(const QString& host, quint16 port)
{
    qDebug() << "Connecting to" << host << port;
    ensureSocket();
    m_socket->connectToHost(host, port);
}

void NetworkClient::disconnectFromServer()
{
    ensureSocket();
    m_socket->disconnectFromHost();
}

void NetworkClient::sendJsonMessage(const QJsonObject& message)
{
    ensureSocket();
    QByteArray payload = QJsonDocument(message).toJson(QJsonDocument::Compact);

    QByteArray frame;
    QDataStream stream(&frame, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::BigEndian);
    stream << static_cast<quint32>(payload.size());
    frame.append(payload);

    m_socket->write(frame);
    m_socket->flush();
}

void NetworkClient::onConnected()
{
    qDebug() << "Connected to server";
    m_readBuffer.clear();
    m_lengthRead = false;
    emit connected();
}

void NetworkClient::onDisconnected()
{
    qDebug() << "Disconnected from server";
    emit disconnected();
}

void NetworkClient::onReadyRead()
{
    m_readBuffer.append(m_socket->readAll());

    while (true) {
        if (!m_lengthRead) {
            if (static_cast<quint32>(m_readBuffer.size()) < sizeof(quint32))
                return;

            QDataStream stream(m_readBuffer.left(sizeof(quint32)));
            stream.setByteOrder(QDataStream::BigEndian);
            stream >> m_expectedLength;
            m_readBuffer.remove(0, sizeof(quint32));
            m_lengthRead = true;
        }

        if (static_cast<quint32>(m_readBuffer.size()) < m_expectedLength)
            return;

        QByteArray payload = m_readBuffer.left(m_expectedLength);
        m_readBuffer.remove(0, m_expectedLength);
        m_lengthRead = false;

        QJsonParseError err;
        QJsonDocument doc = QJsonDocument::fromJson(payload, &err);
        if (err.error == QJsonParseError::NoError && doc.isObject()) {
            emit messageReceived(doc.object());
        } else {
            qWarning() << "Malformed JSON message:" << err.errorString();
        }
    }
}

void NetworkClient::onSocketError(QAbstractSocket::SocketError error)
{
    Q_UNUSED(error)
    emit connectionError(m_socket->errorString());
}
