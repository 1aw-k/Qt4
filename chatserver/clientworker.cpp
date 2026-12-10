#include "clientworker.h"

#include "chatprotocol.h"

#include <QAbstractSocket>
#include <QHostAddress>
#include <QTcpSocket>
#include <QThread>
#include <QTimer>

ClientWorker::ClientWorker(QTcpSocket *socket, quint64 clientId, QObject *parent)
    : QObject(parent)
    , m_socket(socket)
    , m_clientId(clientId)
{
    m_socket->setParent(this);
    m_endpoint = QStringLiteral("%1:%2")
                     .arg(m_socket->peerAddress().toString())
                     .arg(m_socket->peerPort());

    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWorker::onDisconnected);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &ClientWorker::onSocketError);
}

ClientWorker::~ClientWorker()
{
    if (m_socket)
        m_socket->abort();
}

quint64 ClientWorker::clientId() const
{
    return m_clientId;
}

QString ClientWorker::endpoint() const
{
    return m_endpoint;
}

void ClientWorker::sendMessage(const QJsonObject &message)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    m_socket->write(ChatProtocol::encode(message));
}

void ClientWorker::disconnectClient()
{
    if (!m_socket)
        return;

    if (m_socket->state() == QAbstractSocket::UnconnectedState) {
        onDisconnected();
        return;
    }

    m_socket->disconnectFromHost();
}

void ClientWorker::shutdown()
{
    if (m_shutdownRequested)
        return;

    m_shutdownRequested = true;
    if (!m_socket || m_socket->state() == QAbstractSocket::UnconnectedState) {
        QThread::currentThread()->quit();
        return;
    }

    m_socket->disconnectFromHost();
    if (m_socket->state() == QAbstractSocket::UnconnectedState) {
        QThread::currentThread()->quit();
        return;
    }

    QTimer::singleShot(1500, this, [this]() {
        if (m_socket)
            m_socket->abort();
        QThread::currentThread()->quit();
    });
}

void ClientWorker::onReadyRead()
{
    if (!m_socket)
        return;

    QString parseError;
    const QList<QJsonObject> messages =
        ChatProtocol::takeMessages(m_receiveBuffer, m_socket->readAll(), &parseError);

    if (!parseError.isEmpty())
        emit logLine(QStringLiteral("客户端 %1 协议错误：%2").arg(m_endpoint, parseError));

    for (const QJsonObject &message : messages)
        emit jsonReceived(m_clientId, message);
}

void ClientWorker::onDisconnected()
{
    if (m_disconnectEmitted)
        return;

    m_disconnectEmitted = true;
    emit clientDisconnected(m_clientId);

    if (m_shutdownRequested)
        QThread::currentThread()->quit();
}

void ClientWorker::onSocketError()
{
    if (!m_socket)
        return;

    emit transportError(m_clientId, m_socket->errorString());
}
