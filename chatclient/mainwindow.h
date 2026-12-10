#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QJsonObject>
#include <QMainWindow>
#include <QStringList>

class ChatClient;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QTextBrowser;
class QThread;
class QCloseEvent;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void connectRequested(const QString &host, quint16 port,
                          const QString &username);
    void disconnectRequested();
    void sendPublicRequested(const QString &text);
    void sendPrivateRequested(const QString &target, const QString &text);

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void login();
    void exitChatRoom();
    void onTransportConnected();
    void onConnectionFailed(const QString &message);
    void onTransportDisconnected(const QString &message);
    void onLoginSucceeded(const QString &username);
    void onLoginFailed(const QString &message);
    void onUserListUpdated(const QStringList &users);
    void onMessageReceived(const QJsonObject &message);
    void onProtocolError(const QString &message);
    void sendMessage();

private:
    void buildUi();
    QWidget *createLoginPage();
    QWidget *createChatPage();
    void applyStyle();
    void setLoginFormEnabled(bool enabled);
    void setComposerEnabled(bool enabled);
    void returnToLoginPage(const QString &message = QString());
    void appendSystemLine(const QString &text);
    void appendChatLine(const QString &prefix, const QString &text,
                        const QString &time);
    void stopClientThread();

    ChatClient *m_client;
    QThread *m_clientThread;
    QStackedWidget *m_pages;
    QWidget *m_loginPage;
    QWidget *m_chatPage;
    QLineEdit *m_hostEdit;
    QLineEdit *m_usernameEdit;
    QPushButton *m_loginButton;
    QLabel *m_loginStatusLabel;
    QLabel *m_onlineLabel;
    QTextBrowser *m_chatView;
    QListWidget *m_userList;
    QComboBox *m_targetCombo;
    QLineEdit *m_messageEdit;
    QPushButton *m_sendButton;
    QPushButton *m_exitButton;
    bool m_transportConnected;
    bool m_loggedIn;
    QString m_currentUser;
};

#endif // MAINWINDOW_H
