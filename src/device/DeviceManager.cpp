#include "DeviceManager.h"

DeviceManager::DeviceManager(QObject* parent)
    : QObject(parent)
{
}

DeviceManager::~DeviceManager()
{
    stopAllDevices();
}

bool DeviceManager::registerDevice(const QString& deviceId, QSharedPointer<AbstractDevice> device)
{
    QMutexLocker locker(&m_mutex);
    
    if (m_devices.contains(deviceId)) {
        return false;
    }
    
    m_devices[deviceId] = device;
    
    connect(device.data(), &AbstractDevice::statusChanged,
            this, [this, deviceId](AbstractDevice::DeviceStatus status) {
        emit deviceStatusChanged(deviceId, status);
    });
    
    connect(device.data(), &AbstractDevice::errorOccurred,
            this, [this, deviceId](int code, const QString& message) {
        emit deviceError(deviceId, code, message);
    });
    
    emit deviceRegistered(deviceId);
    return true;
}

bool DeviceManager::unregisterDevice(const QString& deviceId)
{
    QMutexLocker locker(&m_mutex);
    
    auto it = m_devices.find(deviceId);
    if (it == m_devices.end()) {
        return false;
    }
    
    (*it)->stop();
    m_devices.remove(deviceId);
    
    emit deviceUnregistered(deviceId);
    return true;
}

QSharedPointer<AbstractDevice> DeviceManager::getDevice(const QString& deviceId) const
{
    QMutexLocker locker(&m_mutex);
    return m_devices.value(deviceId);
}

QStringList DeviceManager::getDeviceIds() const
{
    QMutexLocker locker(&m_mutex);
    return m_devices.keys();
}

int DeviceManager::getDeviceCount() const
{
    QMutexLocker locker(&m_mutex);
    return m_devices.size();
}

bool DeviceManager::hasDevice(const QString& deviceId) const
{
    QMutexLocker locker(&m_mutex);
    return m_devices.contains(deviceId);
}

QSharedPointer<AbstractDevice> DeviceManager::createDevice(const QString& type, const QString& deviceId)
{
    Q_UNUSED(type);
    Q_UNUSED(deviceId);
    return nullptr;
}

void DeviceManager::startAllDevices()
{
    QMutexLocker locker(&m_mutex);
    
    for (auto& device : m_devices) {
        device->start();
    }
}

void DeviceManager::stopAllDevices()
{
    QMutexLocker locker(&m_mutex);
    
    for (auto& device : m_devices) {
        device->stop();
    }
}

void DeviceManager::stopDevice(const QString& deviceId)
{
    QMutexLocker locker(&m_mutex);
    
    auto device = m_devices.value(deviceId);
    if (device) {
        device->stop();
    }
}

QVariantMap DeviceManager::readAllDevices()
{
    QMutexLocker locker(&m_mutex);
    
    QVariantMap result;
    for (auto& device : m_devices) {
        result[device->deviceId()] = device->readData();
    }
    
    return result;
}

QVariantMap DeviceManager::readDevice(const QString& deviceId)
{
    QMutexLocker locker(&m_mutex);
    
    auto device = m_devices.value(deviceId);
    if (device) {
        return device->readData();
    }
    
    return QVariantMap();
}

bool DeviceManager::writeToDevice(const QString& deviceId, const QVariantMap& data)
{
    QMutexLocker locker(&m_mutex);
    
    auto device = m_devices.value(deviceId);
    if (device) {
        return device->writeData(data);
    }
    
    return false;
}

QStringList DeviceManager::getDevicesByType(const QString& type) const
{
    QMutexLocker locker(&m_mutex);
    
    QStringList result;
    for (auto& device : m_devices) {
        if (device->deviceType() == type) {
            result.append(device->deviceId());
        }
    }
    
    return result;
}

QStringList DeviceManager::getDevicesByStatus(AbstractDevice::DeviceStatus status) const
{
    QMutexLocker locker(&m_mutex);
    
    QStringList result;
    for (auto& device : m_devices) {
        if (device->status() == status) {
            result.append(device->deviceId());
        }
    }
    
    return result;
}
