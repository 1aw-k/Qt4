#include "chatclient.h"

#include "chatprotocol.h"

#include <QAbstractSocket>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTcpSocket>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
    , m_loggedIn(false)
{
    connect(m_socket, &QTcpSocket::connected,
            this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::readyRead,
            this, &ChatClient::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected,
            this, &ChatClient::onDisconnected);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &ChatClient::onSocketError);
}

ChatClient::~ChatClient()
{
    if (m_socket)
        m_socket->abort();
}

void ChatClient::connectToServer(const QString &host, quint16 port,
                                 const QString &username)
{
    if (host.trimmed().isEmpty() || username.trimmed().isEmpty())
        return;

    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->abort();

    m_receiveBuffer.clear();
    m_lastError.clear();
    m_username = username.trimmed();
    m_loggedIn = false;
    m_socket->connectToHost(host.trimmed(), port);
}

void ChatClient::disconnectFromServer()
{
    if (!m_socket)
        return;

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        sendObject({{QStringLiteral("type"), QStringLiteral("quit")}});
        m_socket->disconnectFromHost();
    } else {
        m_socket->abort();
    }
}

void ChatClient::sendPublicMessage(const QString &text)
{
    if (!m_loggedIn || text.trimmed().isEmpty())
        return;

    sendObject({
        {QStringLiteral("type"), QStringLiteral("chat")},
        {QStringLiteral("text"), text.trimmed()}
    });
}

void ChatClient::sendPrivateMessage(const QString &target, const QString &text)
{
    if (!m_loggedIn || target.trimmed().isEmpty() || text.trimmed().isEmpty())
        return;

    sendObject({
        {QStringLiteral("type"), QStringLiteral("private")},
        {QStringLiteral("to"), target.trimmed()},
        {QStringLiteral("text"), text.trimmed()}
    });
}

void ChatClient::prepareForShutdown()
{
    if (m_socket)
        m_socket->abort();
}

void ChatClient::onConnected()
{
    m_lastError.clear();
    emit transportConnected();
    sendHello();
}

void ChatClient::onReadyRead()
{
    QString parseError;
    const QList<QJsonObject> messages =
        ChatProtocol::takeMessages(m_receiveBuffer, m_socket->readAll(), &parseError);

    if (!parseError.isEmpty())
        emit protocolError(parseError);

    for (const QJsonObject &message : messages) {
        const QString type = message.value(QStringLiteral("type")).toString();
        if (type == QStringLiteral("login_ok")) {
            m_loggedIn = true;
            emit loginSucceeded(message.value(QStringLiteral("username"))
                                    .toString(m_username));
        } else if (type == QStringLiteral("login_error")) {
            m_loggedIn = false;
            emit loginFailed(message.value(QStringLiteral("text")).toString());
        } else if (type == QStringLiteral("userlist")) {
            QStringList users;
            const QJsonArray values =
                message.value(QStringLiteral("users")).toArray();
            for (const QJsonValue &value : values) {
                if (value.isString())
                    users.append(value.toString());
            }
            emit userListUpdated(users);
        } else if (type == QStringLiteral("error")) {
            emit protocolError(message.value(QStringLiteral("text")).toString());
        }

        emit messageReceived(message);
    }
}

void ChatClient::onDisconnected()
{
    m_loggedIn = false;
    m_receiveBuffer.clear();
    const QString reason = m_lastError.isEmpty()
                               ? QStringLiteral("连接已断开")
                               : m_lastError;
    emit transportDisconnected(reason);
}

void ChatClient::onSocketError()
{
    m_lastError = m_socket->errorString();
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        emit connectionFailed(m_lastError);
}

void ChatClient::sendObject(const QJsonObject &message)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    m_socket->write(ChatProtocol::encode(message));
}

void ChatClient::sendHello()
{
    sendObject({
        {QStringLiteral("type"), QStringLiteral("hello")},
        {QStringLiteral("username"), m_username}
    });
}
