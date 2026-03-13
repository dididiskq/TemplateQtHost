#include "EventBus.h"
#include <QDebug>
#include <QCoreApplication>

const int EventBus::MAX_SUBSCRIBERS_PER_TOPIC = 1000;

EventBus::EventBus(QObject* parent)
    : QObject(parent)
{
}

EventBus::~EventBus()
{
    clear();
}

void EventBus::publish(const QString& topic, const QVariant& data)
{
    QMutexLocker locker(&m_mutex);
    
    auto range = m_subscribers.equal_range(qMakePair(topic, QString()));
    int count = 0;
    
    for (auto it = range.first; it != range.second; ++it) {
        const auto& callback = it.value();
        if (callback) {
            QMetaObject::invokeMethod(qApp, [callback, data]() {
                callback(data);
            }, Qt::QueuedConnection);
            ++count;
        }
    }
    
    if (count > 0) {
        emit messagePublished(topic, count);
    }
}

void EventBus::publish(const QString& topic, QVariant&& data)
{
    QMutexLocker locker(&m_mutex);
    
    auto range = m_subscribers.equal_range(qMakePair(topic, QString()));
    int count = 0;
    
    for (auto it = range.first; it != range.second; ++it) {
        const auto& callback = it.value();
        if (callback) {
            QVariant dataCopy = data;
            QMetaObject::invokeMethod(qApp, [callback, dataCopy]() {
                callback(dataCopy);
            }, Qt::QueuedConnection);
            ++count;
        }
    }
    
    if (count > 0) {
        emit messagePublished(topic, count);
    }
}

void EventBus::unsubscribe(const QString& topic, QObject* receiver)
{
    QMutexLocker locker(&m_mutex);
    
    QString typeName = QString::fromUtf8(typeid(*receiver).name());
    auto key = qMakePair(topic, typeName);
    
    m_subscribers.remove(key);
}

void EventBus::unsubscribeAll(QObject* receiver)
{
    QMutexLocker locker(&m_mutex);
    
    QString typeName = QString::fromUtf8(typeid(*receiver).name());
    
    auto it = m_subscribers.begin();
    while (it != m_subscribers.end()) {
        if (it.key().second == typeName) {
            it = m_subscribers.erase(it);
        } else {
            ++it;
        }
    }
}

void EventBus::clear()
{
    QMutexLocker locker(&m_mutex);
    m_subscribers.clear();
}

int EventBus::getSubscriberCount(const QString& topic) const
{
    QMutexLocker locker(&m_mutex);
    
    int count = 0;
    auto range = m_subscribers.equal_range(qMakePair(topic, QString()));
    for (auto it = range.first; it != range.second; ++it) {
        if (it.value()) {
            ++count;
        }
    }
    return count;
}

QStringList EventBus::getTopics() const
{
    QMutexLocker locker(&m_mutex);
    
    QStringList topics;
    for (auto it = m_subscribers.begin(); it != m_subscribers.end(); ++it) {
        QString topic = it.key().first;
        if (!topics.contains(topic)) {
            topics.append(topic);
        }
    }
    return topics;
}
