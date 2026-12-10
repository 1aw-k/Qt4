#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class ChatServer;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QThread;
class QCloseEvent;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void startServerRequested(quint16 port);
    void stopServerRequested();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void startOrStopServer();
    void setServerState(bool running, const QString &message);
    void appendLog(const QString &text);

private:
    void buildUi();
    void applyStyle();
    void stopServerThread();

    ChatServer *m_server;
    QThread *m_serverThread;
    QSpinBox *m_portSpin;
    QPushButton *m_actionButton;
    QLabel *m_stateLabel;
    QPlainTextEdit *m_logView;
    bool m_serverRunning;
};

#endif // MAINWINDOW_H
