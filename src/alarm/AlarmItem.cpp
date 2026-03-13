#include "AlarmItem.h"

AlarmItem::AlarmItem()
    : m_severity(Severity::Info)
    , m_state(State::Active)
{
    m_id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_timestamp = QDateTime::currentDateTime();
}

AlarmItem::AlarmItem(const QString& source, const QString& message, Severity severity)
    : m_source(source)
    , m_message(message)
    , m_severity(severity)
    , m_state(State::Active)
{
    m_id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    m_timestamp = QDateTime::currentDateTime();
}

void AlarmItem::acknowledge()
{
    if (m_state == State::Active) {
        m_state = State::Acknowledged;
        m_ackTime = QDateTime::currentDateTime();
    }
}

void AlarmItem::clear()
{
    m_state = State::Cleared;
    m_clearTime = QDateTime::currentDateTime();
}
