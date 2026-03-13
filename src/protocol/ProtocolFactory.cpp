#include "ProtocolFactory.h"

ProtocolFactory& ProtocolFactory::instance()
{
    static ProtocolFactory factory;
    return factory;
}

void ProtocolFactory::registerProtocol(const QString& name, ProtocolCreator creator)
{
    m_creators[name] = creator;
}

void ProtocolFactory::unregisterProtocol(const QString& name)
{
    m_creators.remove(name);
}

AbstractProtocol* ProtocolFactory::createProtocol(const QString& name, QObject* parent)
{
    auto it = m_creators.find(name);
    if (it != m_creators.end()) {
        return it.value()(parent);
    }
    return nullptr;
}

QStringList ProtocolFactory::getRegisteredProtocols() const
{
    return m_creators.keys();
}

bool ProtocolFactory::isProtocolRegistered(const QString& name) const
{
    return m_creators.contains(name);
}
