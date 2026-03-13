#pragma once

#include <QObject>
#include <QByteArray>
#include <QVariantMap>

class AbstractProtocol : public QObject
{
    Q_OBJECT

public:
    explicit AbstractProtocol(QObject* parent = nullptr);
    ~AbstractProtocol() override;

    virtual QByteArray encode(const QVariantMap& data) = 0;
    virtual QVariantMap decode(const QByteArray& data) = 0;
    virtual bool validate(const QByteArray& data) = 0;

    virtual QString getProtocolName() const = 0;
    virtual int getProtocolVersion() const;

    void setParameter(const QString& key, const QVariant& value);
    QVariant getParameter(const QString& key) const;

signals:
    void protocolError(int code, const QString& message);
    void dataEncoded(const QByteArray& data);
    void dataDecoded(const QVariantMap& data);

protected:
    QVariantMap m_protocolParams;
};
