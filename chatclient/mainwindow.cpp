#include "mainwindow.h"

#include "chatclient.h"
#include "chatprotocol.h"

#include <QCloseEvent>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMetaObject>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSplitter>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QThread>
#include <QVBoxLayout>

namespace {
const quint16 ServerPort = 8888;

QString roomTitle()
{
    return QStringLiteral("廖宇晖的聊天室（2024414290120）");
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_client(new ChatClient)
    , m_clientThread(new QThread(this))
    , m_pages(nullptr)
    , m_loginPage(nullptr)
    , m_chatPage(nullptr)
    , m_hostEdit(nullptr)
    , m_usernameEdit(nullptr)
    , m_loginButton(nullptr)
    , m_loginStatusLabel(nullptr)
    , m_onlineLabel(nullptr)
    , m_chatView(nullptr)
    , m_userList(nullptr)
    , m_targetCombo(nullptr)
    , m_messageEdit(nullptr)
    , m_sendButton(nullptr)
    , m_exitButton(nullptr)
    , m_transportConnected(false)
    , m_loggedIn(false)
{
    buildUi();
    applyStyle();

    m_client->moveToThread(m_clientThread);
    connect(m_clientThread, &QThread::finished,
            m_client, &QObject::deleteLater);
    connect(this, &MainWindow::connectRequested,
            m_client, &ChatClient::connectToServer);
    connect(this, &MainWindow::disconnectRequested,
            m_client, &ChatClient::disconnectFromServer);
    connect(this, &MainWindow::sendPublicRequested,
            m_client, &ChatClient::sendPublicMessage);
    connect(this, &MainWindow::sendPrivateRequested,
            m_client, &ChatClient::sendPrivateMessage);

    connect(m_client, &ChatClient::transportConnected,
            this, &MainWindow::onTransportConnected);
    connect(m_client, &ChatClient::connectionFailed,
            this, &MainWindow::onConnectionFailed);
    connect(m_client, &ChatClient::transportDisconnected,
            this, &MainWindow::onTransportDisconnected);
    connect(m_client, &ChatClient::loginSucceeded,
            this, &MainWindow::onLoginSucceeded);
    connect(m_client, &ChatClient::loginFailed,
            this, &MainWindow::onLoginFailed);
    connect(m_client, &ChatClient::userListUpdated,
            this, &MainWindow::onUserListUpdated);
    connect(m_client, &ChatClient::messageReceived,
            this, &MainWindow::onMessageReceived);
    connect(m_client, &ChatClient::protocolError,
            this, &MainWindow::onProtocolError);
    m_clientThread->start();

    setComposerEnabled(false);
}

MainWindow::~MainWindow()
{
    stopClientThread();
}

void MainWindow::buildUi()
{
    setWindowTitle(QStringLiteral("聊天室客户端"));
    setFixedSize(720, 520);

    m_pages = new QStackedWidget(this);
    m_loginPage = createLoginPage();
    m_chatPage = createChatPage();
    m_pages->addWidget(m_loginPage);
    m_pages->addWidget(m_chatPage);
    m_pages->setCurrentWidget(m_loginPage);
    setCentralWidget(m_pages);
}

QWidget *MainWindow::createLoginPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(0);

    QFrame *banner = new QFrame(page);
    banner->setObjectName(QStringLiteral("banner"));
    banner->setFixedHeight(50);
    QHBoxLayout *bannerLayout = new QHBoxLayout(banner);
    bannerLayout->setContentsMargins(10, 0, 10, 0);
    QLabel *title = new QLabel(roomTitle(), banner);
    title->setObjectName(QStringLiteral("bannerTitle"));
    bannerLayout->addWidget(title);
    bannerLayout->addStretch();
    pageLayout->addWidget(banner);

    QWidget *body = new QWidget(page);
    QVBoxLayout *bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(20, 20, 20, 20);
    bodyLayout->addStretch();

    QFrame *panel = new QFrame(body);
    panel->setObjectName(QStringLiteral("loginPanel"));
    panel->setFixedSize(460, 210);
    QVBoxLayout *panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(26, 22, 26, 18);
    panelLayout->setSpacing(12);

    QFormLayout *form = new QFormLayout;
    form->setContentsMargins(0, 0, 0, 0);
    form->setHorizontalSpacing(8);
    form->setVerticalSpacing(12);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFieldGrowthPolicy(QFormLayout::FieldsStayAtSizeHint);

    QLabel *hostLabel = new QLabel(QStringLiteral("服务器IP地址："), panel);
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), panel);
    m_hostEdit->setFixedSize(190, 28);
    form->addRow(hostLabel, m_hostEdit);

    QLabel *nameLabel = new QLabel(QStringLiteral("昵称："), panel);
    m_usernameEdit = new QLineEdit(panel);
    m_usernameEdit->setMaxLength(20);
    m_usernameEdit->setFixedSize(190, 28);
    form->addRow(nameLabel, m_usernameEdit);
    panelLayout->addLayout(form);

    m_loginButton = new QPushButton(QStringLiteral("登录聊天室"), panel);
    m_loginButton->setObjectName(QStringLiteral("plainButton"));
    m_loginButton->setFixedSize(150, 30);
    QHBoxLayout *buttonLayout = new QHBoxLayout;
    buttonLayout->addStretch();
    buttonLayout->addWidget(m_loginButton);
    buttonLayout->addStretch();
    panelLayout->addLayout(buttonLayout);

    m_loginStatusLabel = new QLabel(panel);
    m_loginStatusLabel->setObjectName(QStringLiteral("loginStatus"));
    m_loginStatusLabel->setAlignment(Qt::AlignCenter);
    m_loginStatusLabel->setWordWrap(true);
    panelLayout->addWidget(m_loginStatusLabel);

    QHBoxLayout *panelRow = new QHBoxLayout;
    panelRow->addStretch();
    panelRow->addWidget(panel);
    panelRow->addStretch();
    bodyLayout->addLayout(panelRow);
    bodyLayout->addStretch();
    pageLayout->addWidget(body, 1);

    connect(m_loginButton, &QPushButton::clicked,
            this, &MainWindow::login);
    connect(m_hostEdit, &QLineEdit::returnPressed,
            this, &MainWindow::login);
    connect(m_usernameEdit, &QLineEdit::returnPressed,
            this, &MainWindow::login);
    return page;
}

QWidget *MainWindow::createChatPage()
{
    QWidget *page = new QWidget;
    QVBoxLayout *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(0, 0, 0, 0);
    pageLayout->setSpacing(6);

    QFrame *banner = new QFrame(page);
    banner->setObjectName(QStringLiteral("banner"));
    banner->setFixedHeight(50);
    QHBoxLayout *bannerLayout = new QHBoxLayout(banner);
    bannerLayout->setContentsMargins(10, 0, 10, 0);
    QLabel *title = new QLabel(roomTitle(), banner);
    title->setObjectName(QStringLiteral("bannerTitle"));
    bannerLayout->addWidget(title);
    bannerLayout->addStretch();
    pageLayout->addWidget(banner);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, page);
    splitter->setChildrenCollapsible(false);

    m_chatView = new QTextBrowser(splitter);
    m_chatView->setObjectName(QStringLiteral("chatView"));
    m_chatView->setOpenExternalLinks(false);
    splitter->addWidget(m_chatView);

    QWidget *rightPane = new QWidget(splitter);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(4);

    m_onlineLabel = new QLabel(QStringLiteral("在线用户"), rightPane);
    m_onlineLabel->setObjectName(QStringLiteral("onlineLabel"));
    rightLayout->addWidget(m_onlineLabel);

    m_userList = new QListWidget(rightPane);
    m_userList->setObjectName(QStringLiteral("userList"));
    rightLayout->addWidget(m_userList, 1);

    splitter->addWidget(rightPane);
    splitter->setStretchFactor(0, 5);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes(QList<int>() << 455 << 145);
    pageLayout->addWidget(splitter, 1);

    QWidget *composer = new QWidget(page);
    QHBoxLayout *composerLayout = new QHBoxLayout(composer);
    composerLayout->setContentsMargins(6, 0, 6, 6);
    composerLayout->setSpacing(6);

    m_targetCombo = new QComboBox(composer);
    m_targetCombo->addItem(QStringLiteral("所有人"), QString());
    m_targetCombo->setMinimumWidth(92);
    composerLayout->addWidget(m_targetCombo);

    m_messageEdit = new QLineEdit(composer);
    m_messageEdit->setMinimumHeight(24);
    composerLayout->addWidget(m_messageEdit, 1);

    m_sendButton = new QPushButton(QStringLiteral("发送"), composer);
    m_sendButton->setObjectName(QStringLiteral("plainButton"));
    m_sendButton->setMinimumWidth(68);
    composerLayout->addWidget(m_sendButton);

    m_exitButton = new QPushButton(QStringLiteral("退出"), composer);
    m_exitButton->setObjectName(QStringLiteral("plainButton"));
    m_exitButton->setMinimumWidth(68);
    composerLayout->addWidget(m_exitButton);

    pageLayout->addWidget(composer);

    connect(m_sendButton, &QPushButton::clicked,
            this, &MainWindow::sendMessage);
    connect(m_messageEdit, &QLineEdit::returnPressed,
            this, &MainWindow::sendMessage);
    connect(m_exitButton, &QPushButton::clicked,
            this, &MainWindow::exitChatRoom);
    return page;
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
        QFrame#banner {
            background: #00a383;
            border: 1px solid #008f73;
        }
        QLabel#bannerTitle {
            color: #ffffff;
            font-family: "SimSun";
            font-size: 16pt;
            font-weight: 400;
        }
        QFrame#loginPanel {
            background: #ffffff;
            border: 1px solid #777777;
            border-radius: 18px;
        }
        QLineEdit, QComboBox {
            background: #ffffff;
            border: 1px solid #7f9db9;
            border-radius: 0;
            padding: 3px 4px;
        }
        QComboBox {
            min-height: 24px;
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
        QTextBrowser#chatView, QListWidget#userList {
            background: #ffffff;
            border: 1px solid #72c7d8;
            padding: 4px;
        }
        QLabel#onlineLabel {
            color: #333333;
            padding-left: 2px;
        }
        QLabel#loginStatus {
            color: #5f6368;
            min-height: 18px;
        }
        QSplitter::handle {
            background: #ffffff;
            width: 2px;
        }
    )"));
}

void MainWindow::login()
{
    if (m_transportConnected)
        return;

    const QString host = m_hostEdit->text().trimmed();
    const QString username = m_usernameEdit->text().trimmed();
    if (host.isEmpty() || username.isEmpty()) {
        m_loginStatusLabel->setText(QStringLiteral("请填写服务器IP地址和昵称"));
        m_loginStatusLabel->setStyleSheet(QStringLiteral("color:#b42318;"));
        return;
    }

    setLoginFormEnabled(false);
    m_loginStatusLabel->setStyleSheet(QStringLiteral("color:#555555;"));
    m_loginStatusLabel->setText(QStringLiteral("正在连接服务器..."));
    emit connectRequested(host, ServerPort, username);
}

void MainWindow::exitChatRoom()
{
    m_exitButton->setEnabled(false);
    emit disconnectRequested();
    returnToLoginPage(QStringLiteral("正在退出聊天室..."));
    setLoginFormEnabled(false);
}

void MainWindow::onTransportConnected()
{
    m_transportConnected = true;
    m_loginStatusLabel->setStyleSheet(QStringLiteral("color:#555555;"));
    m_loginStatusLabel->setText(QStringLiteral("已连接，正在登录..."));
}

void MainWindow::onConnectionFailed(const QString &message)
{
    m_transportConnected = false;
    m_loggedIn = false;
    setLoginFormEnabled(true);
    m_loginStatusLabel->setStyleSheet(QStringLiteral("color:#b42318;"));
    m_loginStatusLabel->setText(message);
}

void MainWindow::onTransportDisconnected(const QString &message)
{
    m_transportConnected = false;
    m_loggedIn = false;
    returnToLoginPage(message);
}

void MainWindow::onLoginSucceeded(const QString &username)
{
    m_transportConnected = true;
    m_loggedIn = true;
    m_currentUser = username;
    m_onlineLabel->setText(QStringLiteral("在线用户"));
    m_pages->setCurrentWidget(m_chatPage);
    setComposerEnabled(true);
    m_messageEdit->setFocus();
}

void MainWindow::onLoginFailed(const QString &message)
{
    m_loggedIn = false;
    setLoginFormEnabled(true);
    m_loginStatusLabel->setStyleSheet(QStringLiteral("color:#b42318;"));
    m_loginStatusLabel->setText(message);
}

void MainWindow::onUserListUpdated(const QStringList &users)
{
    m_userList->clear();
    m_userList->addItems(users);
    m_onlineLabel->setText(QStringLiteral("在线用户（%1）").arg(users.size()));

    const QString selected = m_targetCombo->currentData().toString();
    const QSignalBlocker blocker(m_targetCombo);
    m_targetCombo->clear();
    m_targetCombo->addItem(QStringLiteral("所有人"), QString());
    for (const QString &user : users) {
        if (user != m_currentUser)
            m_targetCombo->addItem(user, user);
    }

    int index = m_targetCombo->findData(selected);
    if (index < 0)
        index = 0;
    m_targetCombo->setCurrentIndex(index);
}

void MainWindow::onMessageReceived(const QJsonObject &message)
{
    const QString type = message.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("chat")) {
        appendChatLine(
            message.value(QStringLiteral("from")).toString(),
            message.value(QStringLiteral("text")).toString(),
            message.value(QStringLiteral("time")).toString());
    } else if (type == QStringLiteral("private")) {
        const QString from = message.value(QStringLiteral("from")).toString();
        const QString to = message.value(QStringLiteral("to")).toString();
        appendChatLine(
            QStringLiteral("%1 -> %2").arg(from, to),
            message.value(QStringLiteral("text")).toString(),
            message.value(QStringLiteral("time")).toString());
    } else if (type == QStringLiteral("system")) {
        appendSystemLine(message.value(QStringLiteral("text")).toString());
    } else if (type == QStringLiteral("error")) {
        appendSystemLine(message.value(QStringLiteral("text")).toString());
    }
}

void MainWindow::onProtocolError(const QString &message)
{
    appendSystemLine(message);
}

void MainWindow::sendMessage()
{
    if (!m_loggedIn)
        return;

    const QString text = m_messageEdit->text().trimmed();
    if (text.isEmpty())
        return;

    const QString target = m_targetCombo->currentData().toString();
    if (target.isEmpty())
        emit sendPublicRequested(text);
    else
        emit sendPrivateRequested(target, text);

    m_messageEdit->clear();
    m_messageEdit->setFocus();
}

void MainWindow::setLoginFormEnabled(bool enabled)
{
    m_hostEdit->setEnabled(enabled);
    m_usernameEdit->setEnabled(enabled);
    m_loginButton->setEnabled(enabled);
}

void MainWindow::setComposerEnabled(bool enabled)
{
    m_messageEdit->setEnabled(enabled);
    m_sendButton->setEnabled(enabled);
    m_targetCombo->setEnabled(enabled);
}

void MainWindow::returnToLoginPage(const QString &message)
{
    m_transportConnected = false;
    m_loggedIn = false;
    m_currentUser.clear();
    m_pages->setCurrentWidget(m_loginPage);
    setLoginFormEnabled(true);
    setComposerEnabled(false);
    m_userList->clear();
    m_onlineLabel->setText(QStringLiteral("在线用户"));
    m_targetCombo->clear();
    m_targetCombo->addItem(QStringLiteral("所有人"), QString());
    m_chatView->clear();

    if (!message.isEmpty()) {
        m_loginStatusLabel->setStyleSheet(QStringLiteral("color:#555555;"));
        m_loginStatusLabel->setText(message);
    }
}

void MainWindow::appendSystemLine(const QString &text)
{
    if (text.trimmed().isEmpty())
        return;

    m_chatView->append(QStringLiteral("[%1] %2")
                           .arg(ChatProtocol::currentTime(), text.toHtmlEscaped()));
}

void MainWindow::appendChatLine(const QString &prefix, const QString &text,
                                const QString &time)
{
    m_chatView->append(QStringLiteral("%1 : %2")
                           .arg(prefix,
                                text.toHtmlEscaped()));
    Q_UNUSED(time)
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    stopClientThread();
    event->accept();
}

void MainWindow::stopClientThread()
{
    if (!m_clientThread)
        return;

    if (m_clientThread->isRunning()) {
        QMetaObject::invokeMethod(m_client, "prepareForShutdown",
                                  Qt::BlockingQueuedConnection);
        m_clientThread->quit();
        m_clientThread->wait(3000);
    }
}
