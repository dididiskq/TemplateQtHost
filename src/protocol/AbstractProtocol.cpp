#include "AbstractProtocol.h"

AbstractProtocol::AbstractProtocol(QObject* parent)
    : QObject(parent)
{
}

AbstractProtocol::~AbstractProtocol()
{
}

int AbstractProtocol::getProtocolVersion() const
{
    return 1;
}

void AbstractProtocol::setParameter(const QString& key, const QVariant& value)
{
    m_protocolParams[key] = value;
}

QVariant AbstractProtocol::getParameter(const QString& key) const
{
    return m_protocolParams.value(key);
}
