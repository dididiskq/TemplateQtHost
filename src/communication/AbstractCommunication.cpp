#include "AbstractCommunication.h"

AbstractCommunication::AbstractCommunication(QObject* parent)
    : QObject(parent)
{
}

AbstractCommunication::~AbstractCommunication()
{
}

void AbstractCommunication::setParameter(const QString& key, const QVariant& value)
{
    m_parameters[key] = value;
}

QVariant AbstractCommunication::getParameter(const QString& key) const
{
    return m_parameters.value(key);
}
