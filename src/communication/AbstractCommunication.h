#pragma once

#include <QObject>
#include <QByteArray>
#include <QVariantMap>

class AbstractCommunication : public QObject
{
    Q_OBJECT

public:
    explicit AbstractCommunication(QObject* parent = nullptr);
    ~AbstractCommunication() override;

    virtual bool _connect() = 0;
    virtual void disconnect() = 0;
    virtual bool isConnected() const = 0;

    virtual bool send(const QByteArray& data, bool async = true) = 0;
    virtual QByteArray receive(int timeout = 1000) = 0;

    virtual void setParameter(const QString& key, const QVariant& value);
    virtual QVariant getParameter(const QString& key) const;

    virtual QString getConnectionType() const = 0;
    virtual QString getConnectionInfo() const = 0;

signals:
    void dataReceived(const QByteArray& data);
    void connectionStatusChanged(bool connected);
    void errorOccurred(int code, const QString& message);
    void bytesWritten(qint64 bytes);
    void bytesReceived(qint64 bytes);

protected:
    QVariantMap m_parameters;
    bool m_connected = false;
};
