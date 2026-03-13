#pragma once

#include "AbstractCommunication.h"
#include <QUdpSocket>
#include <QHostAddress>

class UdpCommunication : public AbstractCommunication
{
    Q_OBJECT

public:
    explicit UdpCommunication(QObject* parent = nullptr);
    ~UdpCommunication() override;

    bool _connect() override;
    void disconnect() override;
    bool isConnected() const override;

    bool send(const QByteArray& data, bool async = true) override;
    QByteArray receive(int timeout = 1000) override;

    QString getConnectionType() const override;
    QString getConnectionInfo() const override;

    void setBindPort(int port) { setParameter("bindPort", port); }
    void setRemoteHost(const QString& host) { setParameter("remoteHost", host); }
    void setRemotePort(int port) { setParameter("remotePort", port); }
    void setMulticastAddress(const QString& address) { setParameter("multicastAddress", address); }

private:
    QUdpSocket* m_socket;
    QHostAddress m_remoteHost;
    int m_remotePort;
};
