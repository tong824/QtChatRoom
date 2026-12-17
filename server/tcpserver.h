#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <QTcpServer>
#include <QHash>
#include <QStringList>

class ClientWorker;

class TcpServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit TcpServer(QObject *parent = nullptr);
    ~TcpServer();

    bool start(quint16 port);
    void stop();
    bool isListening() const;
    int onlineCount() const;
    QStringList onlineUsers() const;

signals:
    void logMessage(const QString &msg);
    void clientCountChanged(int count);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void onLogin(ClientWorker *worker, const QString &userName);
    void onBroadcast(ClientWorker *worker, const QString &text);
    void onPrivate(ClientWorker *worker, const QString &to, const QString &text);
    void onDisconnect(ClientWorker *worker);

private:
    void registerWorker(ClientWorker *worker, const QString &name);
    void unregisterWorker(ClientWorker *worker);
    void broadcast(const QJsonObject &obj);
    void deliver(ClientWorker *worker, const QJsonObject &obj);
    void refreshUserList();

    QHash<ClientWorker *, QString> m_workerName;
    QHash<QString, ClientWorker *> m_nameWorker;
};

#endif // TCPSERVER_H
