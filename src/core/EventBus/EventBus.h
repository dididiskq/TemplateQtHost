#pragma once

#include <QObject>
#include <QMap>
#include <QMultiMap>
#include <QMutex>
#include <QMutexLocker>
#include <QWeakPointer>
#include <memory>
#include <QVariant>
#include "../core/Singleton.h"

class EventBus : public QObject, public Singleton<EventBus>
{
    Q_OBJECT

public:
    explicit EventBus(QObject* parent = nullptr);
    ~EventBus() override;

    template<typename T>
    void subscribe(const QString& topic, T* receiver, void (T::*method)(const QVariant&))
    {
        QMutexLocker locker(&m_mutex);
        
        auto key = qMakePair(topic, QString::fromUtf8(typeid(T).name()));
        
        QObject* obj = receiver;
        auto wrapper = [receiver, method](const QVariant& data) {
            (receiver->*method)(data);
        };
        
        // m_subscribers[key].append(wrapper);
        m_subscribers.insert(key, wrapper);
    }

    void publish(const QString& topic, const QVariant& data = QVariant());
    void publish(const QString& topic, QVariant&& data);

    void unsubscribe(const QString& topic, QObject* receiver);
    void unsubscribeAll(QObject* receiver);
    void clear();

    int getSubscriberCount(const QString& topic) const;
    QStringList getTopics() const;

signals:
    void messagePublished(const QString& topic, int subscriberCount);

private:
    using Callback = std::function<void(const QVariant&)>;
    using SubscriberKey = QPair<QString, QString>;
    
    QMultiMap<SubscriberKey, Callback> m_subscribers;
    mutable QMutex m_mutex;
    
    static const int MAX_SUBSCRIBERS_PER_TOPIC;
};
