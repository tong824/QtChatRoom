#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QJsonObject>

class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);
    ~ChatClient();

    void connectToServer(const QString &host, quint16 port, const QString &userName);
    void sendChat(const QString &text);
    void sendPrivate(const QString &to, const QString &text);
    void disconnectFromServer();
    bool isConnected() const;
    QString userName() const { return m_userName; }

signals:
    void connectedOk();
    void disconnectedFromServer();
    void errorOccurred(const QString &msg);
    void messageReceived(const QJsonObject &obj);

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onError(QAbstractSocket::SocketError socketError);

private:
    void parseFrame(const QString &line);
    void writeFrame(const QJsonObject &obj);

    QTcpSocket *m_socket = nullptr;
    QString m_buffer;
    QString m_userName;
};

#endif // CHATCLIENT_H
