#pragma once

#include <QObject>
#include <QMap>
#include <QQueue>
#include <QMutex>
#include "AlarmItem.h"
#include "../core/Singleton.h"

class AlarmManager : public QObject, public Singleton<AlarmManager>
{
    Q_OBJECT

public:
    explicit AlarmManager(QObject* parent = nullptr);
    ~AlarmManager() override;

    QString raiseAlarm(const QString& source, const QString& message, 
                      AlarmItem::Severity severity = AlarmItem::Severity::Warning);
    
    void acknowledgeAlarm(const QString& alarmId);
    void clearAlarm(const QString& alarmId);
    void clearAllAlarms();

    AlarmItem getAlarm(const QString& alarmId) const;
    QList<AlarmItem> getActiveAlarms() const;
    QList<AlarmItem> getAcknowledgedAlarms() const;
    QList<AlarmItem> getClearedAlarms() const;
    QList<AlarmItem> getAlarmsBySource(const QString& source) const;

    int getActiveAlarmCount() const;
    int getTotalAlarmCount() const;

    void setMaxHistorySize(int size);

signals:
    void alarmRaised(const QString& alarmId, AlarmItem::Severity severity);
    void alarmAcknowledged(const QString& alarmId);
    void alarmCleared(const QString& alarmId);
    void alarmLimitReached();

private:
    void cleanupHistory();

    QMap<QString, AlarmItem> m_alarms;
    QQueue<QString> m_alarmHistory;
    mutable QMutex m_mutex;
    
    int m_maxHistorySize = 1000;
};
