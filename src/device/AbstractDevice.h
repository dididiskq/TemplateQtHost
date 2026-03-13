#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

class AbstractDevice : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString deviceId READ deviceId WRITE setDeviceId NOTIFY deviceIdChanged)
    Q_PROPERTY(QString deviceName READ deviceName NOTIFY deviceNameChanged)
    Q_PROPERTY(DeviceStatus status READ status NOTIFY statusChanged)

public:
    enum class DeviceStatus {
        Offline,
        Connecting,
        Online,
        Error,
        Maintenance
    };
    Q_ENUM(DeviceStatus)

    explicit AbstractDevice(QObject* parent = nullptr);
    ~AbstractDevice() override;

    QString deviceId() const { return m_deviceId; }
    void setDeviceId(const QString& id);

    QString deviceName() const { return m_deviceName; }
    void setDeviceName(const QString& name);

    DeviceStatus status() const { return m_status; }
    void setStatus(DeviceStatus status);

    virtual bool initialize() = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual QVariantMap readData() = 0;
    virtual bool writeData(const QVariantMap& data) = 0;

    virtual QString deviceType() const = 0;
    virtual QString connectionInfo() const;

signals:
    void deviceIdChanged(const QString& newId);
    void deviceNameChanged(const QString& newName);
    void statusChanged(DeviceStatus status);
    void dataReady(const QVariantMap& data);
    void errorOccurred(int code, const QString& message);

protected:
    QString m_deviceId;
    QString m_deviceName;
    DeviceStatus m_status = DeviceStatus::Offline;
};
