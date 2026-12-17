#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QWidget>

class TcpServer;
class QPushButton;
class QSpinBox;
class QLabel;
class QTextBrowser;
class QListWidget;

class ServerWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ServerWindow(QWidget *parent = nullptr);

private slots:
    void toggleServer();
    void appendLog(const QString &msg);
    void onCountChanged(int count);

private:
    TcpServer *m_server;
    QPushButton *m_btnToggle;
    QSpinBox *m_portSpin;
    QLabel *m_statusLabel;
    QLabel *m_countLabel;
    QTextBrowser *m_logBrowser;
    QListWidget *m_userList;
};

#endif // SERVERWINDOW_H
