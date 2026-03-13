#pragma once

#include "AbstractCommunication.h"
#include <QTcpSocket>
#include <QHostAddress>

class TcpCommunication : public AbstractCommunication
{
    Q_OBJECT

public:
    explicit TcpCommunication(QObject* parent = nullptr);
    ~TcpCommunication() override;

    bool _connect() override;
    void disconnect() override;
    bool isConnected() const override;

    bool send(const QByteArray& data, bool async = true) override;
    QByteArray receive(int timeout = 1000) override;

    QString getConnectionType() const override;
    QString getConnectionInfo() const override;

    void setHost(const QString& host) { setParameter("host", host); }
    void setPort(int port) { setParameter("port", port); }
    void setTimeout(int timeout) { setParameter("timeout", timeout); }

private:
    QTcpSocket* m_socket;
};
