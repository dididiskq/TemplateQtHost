#pragma once

#include <QObject>
#include <QMap>
#include <QString>
#include <QSharedPointer>
#include "AbstractDevice.h"
#include<QMutex>
class DeviceManager : public QObject
{
    Q_OBJECT

public:
    explicit DeviceManager(QObject* parent = nullptr);
    ~DeviceManager() override;

    bool registerDevice(const QString& deviceId, QSharedPointer<AbstractDevice> device);
    bool unregisterDevice(const QString& deviceId);

    QSharedPointer<AbstractDevice> getDevice(const QString& deviceId) const;
    QStringList getDeviceIds() const;
    int getDeviceCount() const;

    bool hasDevice(const QString& deviceId) const;

    QSharedPointer<AbstractDevice> createDevice(const QString& type, const QString& deviceId);

    void startAllDevices();
    void stopAllDevices();
    void stopDevice(const QString& deviceId);

    QVariantMap readAllDevices();
    QVariantMap readDevice(const QString& deviceId);

    bool writeToDevice(const QString& deviceId, const QVariantMap& data);

    QStringList getDevicesByType(const QString& type) const;
    QStringList getDevicesByStatus(AbstractDevice::DeviceStatus status) const;

signals:
    void deviceRegistered(const QString& deviceId);
    void deviceUnregistered(const QString& deviceId);
    void deviceStatusChanged(const QString& deviceId, AbstractDevice::DeviceStatus status);
    void deviceError(const QString& deviceId, int code, const QString& message);

private:
    QMap<QString, QSharedPointer<AbstractDevice>> m_devices;
    mutable QMutex m_mutex;
};
