#ifndef CLIENTWORKER_H
#define CLIENTWORKER_H

#include <QObject>
#include <QTcpSocket>
#include <QJsonObject>

/**
 * @brief 每个接入的客户端对应一个 ClientWorker，
 *        通过 moveToThread 放入独立线程中执行 socket 读写，
 *        实现服务器与客户端之间的多线程通讯。
 */
class ClientWorker : public QObject
{
    Q_OBJECT
public:
    explicit ClientWorker(qintptr socketDescriptor, QObject *parent = nullptr);
    ~ClientWorker();

    QString userName() const { return m_userName; }
    void setUserName(const QString &name) { m_userName = name; }

public slots:
    void initSocket();
    void sendJson(const QJsonObject &obj);

signals:
    void loginRequest(ClientWorker *worker, const QString &userName);
    void chatBroadcast(ClientWorker *worker, const QString &text);
    void privateMessage(ClientWorker *worker, const QString &to, const QString &text);
    void disconnected(ClientWorker *worker);
    void logMessage(const QString &msg);
    void aboutToClose();

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    void parseFrame(const QString &line);
    void writeFrame(const QJsonObject &obj);

    qintptr m_socketDescriptor;
    QTcpSocket *m_socket = nullptr;
    QString m_buffer;
    QString m_userName;
};

#endif // CLIENTWORKER_H
