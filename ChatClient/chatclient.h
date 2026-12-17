#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QJsonObject>
#include <QStringList>

class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);

    bool isConnected() const;

signals:
    void connected();
    void disconnected();
    void messageReceived(const QString &text);
    void jsonReceived(const QJsonObject &docObj);
    void userListReceived(const QStringList &list);
    void errorOccurred(const QString &errorString);

private:
    QTcpSocket *m_clientSocket;

public slots:
    void onReadyRead();
    void sendMessage(const QString &text, const QString &type = "message");
    void connectToServer(const QHostAddress &address, quint16 port);
    void disconnectFromHost();
};

#endif // CHATCLIENT_H
