#include "mainwindow.h"

#include <QApplication>
#include <QJsonObject>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("QtChatRoom4 Client"));
    app.setOrganizationName(QStringLiteral("QtChatRoom4"));

    qRegisterMetaType<QJsonObject>("QJsonObject");
    qRegisterMetaType<quint64>("quint64");

    MainWindow window;
    window.show();
    return app.exec();
}
