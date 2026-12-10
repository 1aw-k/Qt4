#ifndef CLIENTWORKER_H
#define CLIENTWORKER_H

#include <QJsonObject>
#include <QObject>
#include <QString>

class QTcpSocket;

class ClientWorker : public QObject
{
    Q_OBJECT

public:
    ClientWorker(QTcpSocket *socket, quint64 clientId, QObject *parent = nullptr);
    ~ClientWorker() override;

    quint64 clientId() const;
    QString endpoint() const;

public slots:
    void sendMessage(const QJsonObject &message);
    void disconnectClient();
    void shutdown();

signals:
    void jsonReceived(quint64 clientId, const QJsonObject &message);
    void clientDisconnected(quint64 clientId);
    void logLine(const QString &text);
    void transportError(quint64 clientId, const QString &message);

private slots:
    void onReadyRead();
    void onDisconnected();
    void onSocketError();

private:
    QTcpSocket *m_socket;
    quint64 m_clientId;
    QString m_endpoint;
    QByteArray m_receiveBuffer;
    bool m_disconnectEmitted = false;
    bool m_shutdownRequested = false;
};

#endif // CLIENTWORKER_H
