#include "AbstractDevice.h"

AbstractDevice::AbstractDevice(QObject* parent)
    : QObject(parent)
{
}

AbstractDevice::~AbstractDevice()
{
}

void AbstractDevice::setDeviceId(const QString& id)
{
    if (m_deviceId != id) {
        m_deviceId = id;
        emit deviceIdChanged(id);
    }
}

void AbstractDevice::setDeviceName(const QString& name)
{
    if (m_deviceName != name) {
        m_deviceName = name;
        emit deviceNameChanged(name);
    }
}

void AbstractDevice::setStatus(DeviceStatus status)
{
    if (m_status != status) {
        m_status = status;
        emit statusChanged(status);
    }
}

QString AbstractDevice::connectionInfo() const
{
    return QString();
}
