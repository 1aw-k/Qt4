#include "mainwindow.h"

#include "chatserver.h"

#include <QCloseEvent>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QJsonObject>
#include <QLabel>
#include <QMetaObject>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QThread>
#include <QVBoxLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_server(new ChatServer)
    , m_serverThread(new QThread(this))
    , m_portSpin(nullptr)
    , m_actionButton(nullptr)
    , m_stateLabel(nullptr)
    , m_logView(nullptr)
    , m_serverRunning(false)
{
    buildUi();
    applyStyle();

    m_server->moveToThread(m_serverThread);
    connect(m_serverThread, &QThread::finished,
            m_server, &QObject::deleteLater);
    connect(this, &MainWindow::startServerRequested,
            m_server, &ChatServer::startServer);
    connect(this, &MainWindow::stopServerRequested,
            m_server, &ChatServer::stopServer);
    connect(m_server, &ChatServer::serverStateChanged,
            this, &MainWindow::setServerState);
    connect(m_server, &ChatServer::logLine,
            this, &MainWindow::appendLog);
    m_serverThread->start();

    setServerState(false, QStringLiteral("未启动"));
}

MainWindow::~MainWindow()
{
    stopServerThread();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("聊天室服务器"));
    resize(600, 470);
    setMinimumSize(520, 400);

    QWidget *central = new QWidget(this);
    QVBoxLayout *rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(8, 6, 8, 8);
    rootLayout->setSpacing(6);

    QHBoxLayout *topLayout = new QHBoxLayout;
    topLayout->setContentsMargins(4, 0, 4, 0);
    QLabel *title = new QLabel(QStringLiteral("服务器日志"), central);
    title->setObjectName(QStringLiteral("headingLabel"));
    topLayout->addWidget(title);
    topLayout->addStretch();

    topLayout->addWidget(new QLabel(QStringLiteral("端口"), central));
    m_portSpin = new QSpinBox(central);
    m_portSpin->setRange(1024, 65535);
    m_portSpin->setValue(8888);
    m_portSpin->setMinimumWidth(86);
    topLayout->addWidget(m_portSpin);

    m_stateLabel = new QLabel(QStringLiteral("未启动"), central);
    m_stateLabel->setMinimumWidth(54);
    m_stateLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    topLayout->addWidget(m_stateLabel);
    rootLayout->addLayout(topLayout);

    m_logView = new QPlainTextEdit(central);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(10000);
    m_logView->setObjectName(QStringLiteral("logView"));
    QFont logFont = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    logFont.setPointSize(9);
    m_logView->setFont(logFont);
    rootLayout->addWidget(m_logView, 1);

    QHBoxLayout *bottomLayout = new QHBoxLayout;
    bottomLayout->setContentsMargins(0, 0, 4, 0);
    bottomLayout->addStretch();
    m_actionButton = new QPushButton(QStringLiteral("启动服务器"), central);
    m_actionButton->setObjectName(QStringLiteral("plainButton"));
    m_actionButton->setMinimumWidth(96);
    bottomLayout->addWidget(m_actionButton);
    rootLayout->addLayout(bottomLayout);

    setCentralWidget(central);
    connect(m_actionButton, &QPushButton::clicked,
            this, &MainWindow::startOrStopServer);
}

void MainWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(R"(
        QMainWindow, QWidget {
            background: #ffffff;
            color: #111111;
            font-family: "SimSun";
            font-size: 10pt;
        }
        QLabel {
            background: transparent;
        }
        QLabel#headingLabel {
            color: #222222;
            font-weight: 600;
        }
        QPlainTextEdit#logView {
            background: #ffffff;
            border: 1px solid #777777;
            border-radius: 0;
            padding: 3px;
            selection-background-color: #3ba7c4;
        }
        QSpinBox {
            background: #ffffff;
            border: 1px solid #7f9db9;
            border-radius: 0;
            padding: 2px 4px;
        }
        QPushButton#plainButton {
            background: #ffffff;
            border: 1px solid #777777;
            border-radius: 0;
            padding: 4px 12px;
            min-height: 24px;
        }
        QPushButton#plainButton:hover {
            background: #f3f7f6;
        }
        QPushButton#plainButton:disabled {
            color: #999999;
            background: #f2f2f2;
        }
    )"));
}

void MainWindow::startOrStopServer()
{
    if (m_serverRunning) {
        m_actionButton->setEnabled(false);
        emit stopServerRequested();
    } else {
        m_actionButton->setEnabled(false);
        emit startServerRequested(static_cast<quint16>(m_portSpin->value()));
    }
}

void MainWindow::setServerState(bool running, const QString &message)
{
    m_serverRunning = running;
    m_portSpin->setEnabled(!running);
    m_actionButton->setEnabled(true);
    m_actionButton->setText(running ? QStringLiteral("停止服务器")
                                    : QStringLiteral("启动服务器"));
    m_stateLabel->setText(running ? QStringLiteral("运行中")
                                  : QStringLiteral("未启动"));
    m_stateLabel->setStyleSheet(running
                                    ? QStringLiteral("color:#087f5b;")
                                    : QStringLiteral("color:#666666;"));

    if (!message.isEmpty())
        statusBar()->showMessage(message, 5000);
}

void MainWindow::appendLog(const QString &text)
{
    m_logView->appendPlainText(text);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    stopServerThread();
    event->accept();
}

void MainWindow::stopServerThread()
{
    if (!m_serverThread)
        return;

    if (m_serverThread->isRunning()) {
        QMetaObject::invokeMethod(m_server, "stopServer",
                                  Qt::BlockingQueuedConnection);
        m_serverThread->quit();
        m_serverThread->wait(3000);
    }
}
