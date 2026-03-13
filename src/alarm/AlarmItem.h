#pragma once

#include <QObject>
#include <QDateTime>
#include <QUuid>

class AlarmItem
{
public:
    enum class Severity {
        Info = 0,
        Warning = 1,
        Critical = 2,
        Fatal = 3
    };

    enum class State {
        Active,
        Acknowledged,
        Cleared
    };

    AlarmItem();
    AlarmItem(const QString& source, const QString& message, Severity severity);

    QString id() const { return m_id; }
    QString source() const { return m_source; }
    QString message() const { return m_message; }
    Severity severity() const { return m_severity; }
    State state() const { return m_state; }
    QDateTime timestamp() const { return m_timestamp; }
    QDateTime ackTime() const { return m_ackTime; }
    QDateTime clearTime() const { return m_clearTime; }

    void acknowledge();
    void clear();

    bool isActive() const { return m_state == State::Active; }
    bool isAcknowledged() const { return m_state == State::Acknowledged; }
    bool isCleared() const { return m_state == State::Cleared; }

private:
    QString m_id;
    QString m_source;
    QString m_message;
    Severity m_severity;
    State m_state;
    QDateTime m_timestamp;
    QDateTime m_ackTime;
    QDateTime m_clearTime;
};
