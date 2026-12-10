#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

class QTcpSocket;

class ChatClient : public QObject
{
    Q_OBJECT

public:
    explicit ChatClient(QObject *parent = nullptr);
    ~ChatClient() override;

public slots:
    void connectToServer(const QString &host, quint16 port,
                         const QString &username);
    void disconnectFromServer();
    void sendPublicMessage(const QString &text);
    void sendPrivateMessage(const QString &target, const QString &text);
    void prepareForShutdown();

signals:
    void transportConnected();
    void connectionFailed(const QString &message);
    void transportDisconnected(const QString &message);
    void loginSucceeded(const QString &username);
    void loginFailed(const QString &message);
    void userListUpdated(const QStringList &users);
    void messageReceived(const QJsonObject &message);
    void protocolError(const QString &message);

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onSocketError();

private:
    void sendObject(const QJsonObject &message);
    void sendHello();

    QTcpSocket *m_socket;
    QByteArray m_receiveBuffer;
    QString m_username;
    QString m_lastError;
    bool m_loggedIn;
};

#endif // CHATCLIENT_H
