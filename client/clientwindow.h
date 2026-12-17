#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QWidget>
#include <QJsonObject>

class ChatClient;
class QLineEdit;
class QSpinBox;
class QPushButton;
class QComboBox;
class QTextBrowser;
class QListWidget;
class QLabel;

class ClientWindow : public QWidget
{
    Q_OBJECT
public:
    explicit ClientWindow(QWidget *parent = nullptr);

private slots:
    void toggleConnect();
    void sendMessage();
    void onMessage(const QJsonObject &obj);
    void onConnectedOk();
    void onDisconnected();
    void onError(const QString &msg);

private:
    void resetAfterDisconnect();
    void appendStyled(const QString &html, const QColor &color);

    ChatClient *m_client;
    QLineEdit *m_hostEdit;
    QSpinBox *m_portSpin;
    QLineEdit *m_userEdit;
    QPushButton *m_btnConnect;
    QComboBox *m_recipientCombo;
    QLineEdit *m_msgEdit;
    QPushButton *m_btnSend;
    QTextBrowser *m_chatBrowser;
    QListWidget *m_userList;
    QLabel *m_statusLabel;
    bool m_loggedIn = false;
};

#endif // CLIENTWINDOW_H
