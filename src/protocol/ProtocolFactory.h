#pragma once

#include "AbstractProtocol.h"
#include <QMap>
#include <QString>
#include <functional>

class ProtocolFactory
{
public:
    using ProtocolCreator = std::function<AbstractProtocol*(QObject*)>;

    static ProtocolFactory& instance();

    void registerProtocol(const QString& name, ProtocolCreator creator);
    void unregisterProtocol(const QString& name);

    AbstractProtocol* createProtocol(const QString& name, QObject* parent = nullptr);
    QStringList getRegisteredProtocols() const;

    bool isProtocolRegistered(const QString& name) const;

private:
    ProtocolFactory() = default;
    ~ProtocolFactory() = default;

    ProtocolFactory(const ProtocolFactory&) = delete;
    ProtocolFactory& operator=(const ProtocolFactory&) = delete;

    QMap<QString, ProtocolCreator> m_creators;
};
