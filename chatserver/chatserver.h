#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QSemaphore>
#include <QStringList>

class ClientWorker;
class QTcpServer;
class QTcpSocket;
class QThread;

class ChatServer : public QObject
{
    Q_OBJECT

public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

public slots:
    void startServer(quint16 port);
    void stopServer();

signals:
    void serverStateChanged(bool running, const QString &message);
    void onlineUsersChanged(const QStringList &users);
    void logLine(const QString &text);

private slots:
    void acceptPendingConnections();
    void handleClientMessage(quint64 clientId, const QJsonObject &message);
    void handleClientDisconnected(quint64 clientId);
    void handleTransportError(quint64 clientId, const QString &message);

private:
    struct ClientConnection
    {
        quint64 id = 0;
        QString username;
        QString endpoint;
        ClientWorker *worker = nullptr;
        QThread *thread = nullptr;
        bool slotAcquired = false;
    };

    void handleHello(quint64 clientId, const QJsonObject &message);
    void handleChat(quint64 clientId, const QJsonObject &message);
    void handlePrivateMessage(quint64 clientId, const QJsonObject &message);
    void sendToClient(quint64 clientId, const QJsonObject &message);
    void sendError(quint64 clientId, const QString &text);
    void broadcast(const QJsonObject &message);
    void broadcastUserList();
    void broadcastSystem(const QString &text);
    void removeClient(quint64 clientId, bool announce);
    QStringList usernames() const;
    quint64 findClientByName(const QString &username) const;
    void appendLog(const QString &text);

    QTcpServer *m_tcpServer;
    QHash<quint64, ClientConnection> m_clients;
    QHash<QString, quint64> m_usernameIndex;
    QSemaphore m_connectionSlots;
    quint64 m_nextClientId;
    bool m_listening;
    bool m_stopping;
};

#endif // CHATSERVER_H
