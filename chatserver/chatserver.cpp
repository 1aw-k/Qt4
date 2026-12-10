#include "chatserver.h"

#include "chatprotocol.h"
#include "clientworker.h"

#include <QDateTime>
#include <QHostAddress>
#include <QJsonArray>
#include <QMetaObject>
#include <QRegularExpression>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThread>

ChatServer::ChatServer(QObject *parent)
    : QObject(parent)
    , m_tcpServer(new QTcpServer(this))
    , m_connectionSlots(64)
    , m_nextClientId(1)
    , m_listening(false)
    , m_stopping(false)
{
    connect(m_tcpServer, &QTcpServer::newConnection,
            this, &ChatServer::acceptPendingConnections);
}

ChatServer::~ChatServer()
{
    if (m_listening)
        stopServer();
}

void ChatServer::startServer(quint16 port)
{
    if (m_listening) {
        emit serverStateChanged(true, QStringLiteral("服务器已经在运行"));
        return;
    }

    if (!m_tcpServer->listen(QHostAddress::Any, port)) {
        const QString message =
            QStringLiteral("启动失败：%1").arg(m_tcpServer->errorString());
        appendLog(message);
        emit serverStateChanged(false, message);
        return;
    }

    m_stopping = false;
    m_listening = true;
    const QString message =
        QStringLiteral("正在监听端口 %1").arg(m_tcpServer->serverPort());
    appendLog(message);
    emit serverStateChanged(true, message);
    emit onlineUsersChanged(QStringList());
}

void ChatServer::stopServer()
{
    if (!m_listening)
        return;

    m_stopping = true;
    m_tcpServer->close();
    m_listening = false;

    const QJsonObject closingMessage = {
        {QStringLiteral("type"), QStringLiteral("system")},
        {QStringLiteral("text"), QStringLiteral("服务器已关闭，请稍后重试")},
        {QStringLiteral("time"), ChatProtocol::currentTime()}
    };

    const QList<ClientConnection> connections = m_clients.values();
    for (ClientConnection connection : connections) {
        sendToClient(connection.id, closingMessage);
        if (connection.worker) {
            QMetaObject::invokeMethod(connection.worker, "shutdown",
                                      Qt::QueuedConnection);
        }
        if (connection.slotAcquired)
            m_connectionSlots.release();
    }

    m_clients.clear();
    m_usernameIndex.clear();
    emit onlineUsersChanged(QStringList());

    appendLog(QStringLiteral("服务器已停止"));
    emit serverStateChanged(false, QStringLiteral("服务器已停止"));
    m_stopping = false;
}

void ChatServer::acceptPendingConnections()
{
    while (m_tcpServer->hasPendingConnections()) {
        QTcpSocket *socket = m_tcpServer->nextPendingConnection();
        socket->setParent(nullptr);

        const QString peer =
            QStringLiteral("%1:%2")
                .arg(socket->peerAddress().toString())
                .arg(socket->peerPort());

        if (!m_connectionSlots.tryAcquire(1)) {
            const QJsonObject busyMessage = {
                {QStringLiteral("type"), QStringLiteral("login_error")},
                {QStringLiteral("text"), QStringLiteral("服务器连接数已满")}
            };
            socket->write(ChatProtocol::encode(busyMessage));
            socket->disconnectFromHost();
            socket->deleteLater();
            appendLog(QStringLiteral("拒绝连接 %1：连接数已满").arg(peer));
            continue;
        }

        const quint64 clientId = m_nextClientId++;
        ClientWorker *worker = new ClientWorker(socket, clientId);
        QThread *thread = new QThread(this);

        ClientConnection connection;
        connection.id = clientId;
        connection.endpoint = peer;
        connection.worker = worker;
        connection.thread = thread;
        connection.slotAcquired = true;
        m_clients.insert(clientId, connection);

        connect(worker, &ClientWorker::jsonReceived,
                this, &ChatServer::handleClientMessage);
        connect(worker, &ClientWorker::clientDisconnected,
                this, &ChatServer::handleClientDisconnected);
        connect(worker, &ClientWorker::transportError,
                this, &ChatServer::handleTransportError);
        connect(worker, &ClientWorker::logLine,
                this, &ChatServer::appendLog);
        connect(thread, &QThread::finished, worker, &QObject::deleteLater);
        connect(thread, &QThread::finished, thread, &QObject::deleteLater);

        worker->moveToThread(thread);
        thread->start();
        appendLog(QStringLiteral("收到连接 %1，分配客户端 ID %2")
                      .arg(peer)
                      .arg(clientId));
    }
}

void ChatServer::handleClientMessage(quint64 clientId, const QJsonObject &message)
{
    if (!m_clients.contains(clientId))
        return;

    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("hello")) {
        handleHello(clientId, message);
    } else if (type == QStringLiteral("chat")) {
        handleChat(clientId, message);
    } else if (type == QStringLiteral("private")) {
        handlePrivateMessage(clientId, message);
    } else if (type == QStringLiteral("quit")) {
        removeClient(clientId, true);
    } else {
        sendError(clientId, QStringLiteral("未知消息类型：%1").arg(type));
    }
}

void ChatServer::handleHello(quint64 clientId, const QJsonObject &message)
{
    auto it = m_clients.find(clientId);
    if (it == m_clients.end())
        return;

    ClientConnection &connection = it.value();
    if (!connection.username.isEmpty()) {
        sendError(clientId, QStringLiteral("已经登录，不能重复登录"));
        return;
    }

    const QString username =
        message.value(QStringLiteral("username")).toString().trimmed();
    const QRegularExpression validName(
        QStringLiteral("^[\\p{L}\\p{N}_-]{1,20}$"));

    if (!validName.match(username).hasMatch()) {
        sendError(clientId, QStringLiteral("昵称需为 1-20 个文字、数字、下划线或短横线"));
        if (connection.worker) {
            QMetaObject::invokeMethod(connection.worker, "disconnectClient",
                                      Qt::QueuedConnection);
        }
        return;
    }

    const QString normalized = username.toCaseFolded();
    if (m_usernameIndex.contains(normalized)) {
        sendError(clientId, QStringLiteral("昵称已被占用"));
        if (connection.worker) {
            QMetaObject::invokeMethod(connection.worker, "disconnectClient",
                                      Qt::QueuedConnection);
        }
        return;
    }

    connection.username = username;
    m_usernameIndex.insert(normalized, clientId);

    const QJsonObject loginOk = {
        {QStringLiteral("type"), QStringLiteral("login_ok")},
        {QStringLiteral("username"), username}
    };
    sendToClient(clientId, loginOk);

    appendLog(QStringLiteral("%1 登录成功，地址 %2")
                  .arg(username, connection.endpoint));
    broadcastSystem(QStringLiteral("%1 加入了聊天室").arg(username));
    broadcastUserList();
}

void ChatServer::handleChat(quint64 clientId, const QJsonObject &message)
{
    const ClientConnection connection = m_clients.value(clientId);
    if (connection.username.isEmpty()) {
        sendError(clientId, QStringLiteral("请先登录再发送消息"));
        return;
    }

    const QString text =
        message.value(QStringLiteral("text")).toString().trimmed();
    if (text.isEmpty())
        return;

    const QJsonObject outgoing = {
        {QStringLiteral("type"), QStringLiteral("chat")},
        {QStringLiteral("from"), connection.username},
        {QStringLiteral("text"), text},
        {QStringLiteral("time"), ChatProtocol::currentTime()}
    };

    appendLog(QStringLiteral("[广播] %1：%2").arg(connection.username, text));
    broadcast(outgoing);
}

void ChatServer::handlePrivateMessage(quint64 clientId, const QJsonObject &message)
{
    const ClientConnection connection = m_clients.value(clientId);
    if (connection.username.isEmpty()) {
        sendError(clientId, QStringLiteral("请先登录再发送消息"));
        return;
    }

    const QString target =
        message.value(QStringLiteral("to")).toString().trimmed();
    const QString text =
        message.value(QStringLiteral("text")).toString().trimmed();
    if (target.isEmpty() || text.isEmpty())
        return;

    const quint64 targetId = findClientByName(target);
    if (targetId == 0 || !m_clients.contains(targetId)) {
        sendError(clientId, QStringLiteral("用户 %1 不在线").arg(target));
        return;
    }
    if (targetId == clientId) {
        sendError(clientId, QStringLiteral("不能给自己发送私聊消息"));
        return;
    }

    const ClientConnection targetConnection = m_clients.value(targetId);
    const QJsonObject outgoing = {
        {QStringLiteral("type"), QStringLiteral("private")},
        {QStringLiteral("from"), connection.username},
        {QStringLiteral("to"), targetConnection.username},
        {QStringLiteral("text"), text},
        {QStringLiteral("time"), ChatProtocol::currentTime()}
    };

    sendToClient(clientId, outgoing);
    sendToClient(targetId, outgoing);

    appendLog(QStringLiteral("[私聊] %1 -> %2：%3")
                  .arg(connection.username, targetConnection.username, text));
}

void ChatServer::handleClientDisconnected(quint64 clientId)
{
    removeClient(clientId, !m_stopping);
}

void ChatServer::handleTransportError(quint64 clientId, const QString &message)
{
    const auto it = m_clients.constFind(clientId);
    if (it == m_clients.constEnd())
        return;

    appendLog(QStringLiteral("客户端 %1（%2）网络错误：%3")
                  .arg(clientId)
                  .arg(it.value().username.isEmpty()
                           ? QStringLiteral("未登录")
                           : it.value().username)
                  .arg(message));
}

void ChatServer::sendToClient(quint64 clientId, const QJsonObject &message)
{
    const auto it = m_clients.constFind(clientId);
    if (it == m_clients.constEnd() || !it.value().worker)
        return;

    ClientWorker *worker = it.value().worker;
    QMetaObject::invokeMethod(worker, "sendMessage", Qt::QueuedConnection,
                              Q_ARG(QJsonObject, message));
}

void ChatServer::sendError(quint64 clientId, const QString &text)
{
    const QJsonObject message = {
        {QStringLiteral("type"), QStringLiteral("error")},
        {QStringLiteral("text"), text}
    };
    sendToClient(clientId, message);
}

void ChatServer::broadcast(const QJsonObject &message)
{
    for (const ClientConnection &connection : m_clients)
        sendToClient(connection.id, message);
}

void ChatServer::broadcastUserList()
{
    const QStringList users = usernames();
    const QJsonObject message = {
        {QStringLiteral("type"), QStringLiteral("userlist")},
        {QStringLiteral("users"), QJsonArray::fromStringList(users)}
    };
    broadcast(message);
    emit onlineUsersChanged(users);
}

void ChatServer::broadcastSystem(const QString &text)
{
    const QJsonObject message = {
        {QStringLiteral("type"), QStringLiteral("system")},
        {QStringLiteral("text"), text},
        {QStringLiteral("time"), ChatProtocol::currentTime()}
    };
    broadcast(message);
}

void ChatServer::removeClient(quint64 clientId, bool announce)
{
    auto it = m_clients.find(clientId);
    if (it == m_clients.end())
        return;

    const ClientConnection connection = it.value();
    if (!connection.username.isEmpty())
        m_usernameIndex.remove(connection.username.toCaseFolded());

    if (connection.thread)
        connection.thread->quit();
    if (connection.slotAcquired)
        m_connectionSlots.release();

    m_clients.erase(it);

    if (!connection.username.isEmpty()) {
        appendLog(QStringLiteral("%1 已离开，地址 %2")
                      .arg(connection.username, connection.endpoint));
        if (announce) {
            broadcastSystem(QStringLiteral("%1 离开了聊天室")
                                .arg(connection.username));
            broadcastUserList();
        }
    } else {
        appendLog(QStringLiteral("未登录连接 %1 已关闭").arg(connection.endpoint));
    }
}

QStringList ChatServer::usernames() const
{
    QStringList users;
    for (const ClientConnection &connection : m_clients) {
        if (!connection.username.isEmpty())
            users.append(connection.username);
    }
    users.sort(Qt::CaseInsensitive);
    return users;
}

quint64 ChatServer::findClientByName(const QString &username) const
{
    return m_usernameIndex.value(username.toCaseFolded(), 0);
}

void ChatServer::appendLog(const QString &text)
{
    emit logLine(QStringLiteral("[%1] %2")
                     .arg(ChatProtocol::currentDateTime(), text));
}
