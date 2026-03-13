#include "AlarmManager.h"

AlarmManager::AlarmManager(QObject* parent)
    : QObject(parent)
{
}

AlarmManager::~AlarmManager()
{
}

QString AlarmManager::raiseAlarm(const QString& source, const QString& message,
                                AlarmItem::Severity severity)
{
    QMutexLocker locker(&m_mutex);
    
    AlarmItem item(source, message, severity);
    QString alarmId = item.id();
    
    m_alarms[alarmId] = item;
    m_alarmHistory.enqueue(alarmId);
    
    cleanupHistory();
    
    emit alarmRaised(alarmId, severity);
    
    if (severity == AlarmItem::Severity::Critical || 
        severity == AlarmItem::Severity::Fatal) {
        emit alarmLimitReached();
    }
    
    return alarmId;
}

void AlarmManager::acknowledgeAlarm(const QString& alarmId)
{
    QMutexLocker locker(&m_mutex);
    
    auto it = m_alarms.find(alarmId);
    if (it != m_alarms.end()) {
        it.value().acknowledge();
        emit alarmAcknowledged(alarmId);
    }
}

void AlarmManager::clearAlarm(const QString& alarmId)
{
    QMutexLocker locker(&m_mutex);
    
    auto it = m_alarms.find(alarmId);
    if (it != m_alarms.end()) {
        it.value().clear();
        emit alarmCleared(alarmId);
    }
}

void AlarmManager::clearAllAlarms()
{
    QMutexLocker locker(&m_mutex);
    
    for (auto& alarm : m_alarms) {
        alarm.clear();
    }
}

AlarmItem AlarmManager::getAlarm(const QString& alarmId) const
{
    QMutexLocker locker(&m_mutex);
    return m_alarms.value(alarmId);
}

QList<AlarmItem> AlarmManager::getActiveAlarms() const
{
    QMutexLocker locker(&m_mutex);
    
    QList<AlarmItem> result;
    for (const auto& alarm : m_alarms) {
        if (alarm.isActive()) {
            result.append(alarm);
        }
    }
    
    return result;
}

QList<AlarmItem> AlarmManager::getAcknowledgedAlarms() const
{
    QMutexLocker locker(&m_mutex);
    
    QList<AlarmItem> result;
    for (const auto& alarm : m_alarms) {
        if (alarm.isAcknowledged()) {
            result.append(alarm);
        }
    }
    
    return result;
}

QList<AlarmItem> AlarmManager::getClearedAlarms() const
{
    QMutexLocker locker(&m_mutex);
    
    QList<AlarmItem> result;
    for (const auto& alarm : m_alarms) {
        if (alarm.isCleared()) {
            result.append(alarm);
        }
    }
    
    return result;
}

QList<AlarmItem> AlarmManager::getAlarmsBySource(const QString& source) const
{
    QMutexLocker locker(&m_mutex);
    
    QList<AlarmItem> result;
    for (const auto& alarm : m_alarms) {
        if (alarm.source() == source) {
            result.append(alarm);
        }
    }
    
    return result;
}

int AlarmManager::getActiveAlarmCount() const
{
    QMutexLocker locker(&m_mutex);
    
    int count = 0;
    for (const auto& alarm : m_alarms) {
        if (alarm.isActive()) {
            ++count;
        }
    }
    
    return count;
}

int AlarmManager::getTotalAlarmCount() const
{
    QMutexLocker locker(&m_mutex);
    return m_alarms.size();
}

void AlarmManager::setMaxHistorySize(int size)
{
    QMutexLocker locker(&m_mutex);
    m_maxHistorySize = qMax(100, size);
}

void AlarmManager::cleanupHistory()
{
    while (m_alarmHistory.size() > m_maxHistorySize) {
        QString oldestId = m_alarmHistory.dequeue();
        m_alarms.remove(oldestId);
    }
}
