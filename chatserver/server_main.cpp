#include "chatserver.h"
#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QDebug>
#include <QFile>
#include <QJsonObject>
#include <QTextStream>
#include <QTimer>
#include <QtGlobal>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("QtChatRoom4 Server"));
    app.setOrganizationName(QStringLiteral("QtChatRoom4"));

    qRegisterMetaType<QJsonObject>("QJsonObject");
    qRegisterMetaType<quint64>("quint64");

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("QtChatRoom4 chat server"));
    parser.addHelpOption();
    const QCommandLineOption headlessOption(
        QStringLiteral("headless"), QStringLiteral("Run without the main window."));
    const QCommandLineOption portOption(
        QStringList() << QStringLiteral("p") << QStringLiteral("port"),
        QStringLiteral("Listening port (default: 8888)."),
        QStringLiteral("port"), QStringLiteral("8888"));
    const QCommandLineOption exitAfterOption(
        QStringLiteral("exit-after"),
        QStringLiteral("Exit automatically after the given number of seconds."),
        QStringLiteral("seconds"), QStringLiteral("0"));
    parser.addOption(headlessOption);
    parser.addOption(portOption);
    parser.addOption(exitAfterOption);
    parser.process(app);

    if (parser.isSet(headlessOption)) {
        ChatServer server;
        QFile logFile(QStringLiteral("server-headless.log"));
        QTextStream logStream;
        if (logFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            logStream.setDevice(&logFile);
            QObject::connect(&server, &ChatServer::logLine,
                             [&logStream](const QString &line) {
                                 logStream << line << '\n';
                                 logStream.flush();
                             });
            QObject::connect(&server, &ChatServer::serverStateChanged,
                             [&logStream](bool running, const QString &message) {
                                 logStream << (running ? "[STATE] RUNNING "
                                                       : "[STATE] STOPPED ")
                                           << message << '\n';
                                 logStream.flush();
                             });
        }
        QObject::connect(&server, &ChatServer::logLine,
                         [](const QString &line) { qInfo().noquote() << line; });

        bool portOk = false;
        const uint parsedPort = parser.value(portOption).toUInt(&portOk);
        const quint16 port = static_cast<quint16>(parsedPort);
        if (logStream.device())
            logStream << "[START] headless request port=" << port << '\n';
        server.startServer(!portOk || port == 0 ? 8888 : port);

        const int exitAfter = parser.value(exitAfterOption).toInt();
        if (exitAfter > 0)
            QTimer::singleShot(exitAfter * 1000, &app, &QCoreApplication::quit);

        return app.exec();
    }

    MainWindow window;
    window.show();
    return app.exec();
}
