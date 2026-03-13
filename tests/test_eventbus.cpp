#include <QTest>
#include "../core/EventBus/EventBus.h"

class TestEventBus : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_eventBus = EventBus::instance();
        m_eventBus->clear();
    }

    void testPublishSubscribe()
    {
        QVariant receivedData;
        
        m_eventBus->subscribe("test/topic", this, &TestEventBus::onMessage);
        
        QVariant testData("Hello World");
        m_eventBus->publish("test/topic", testData);
        
        QThread::msleep(100);
        
        QCOMPARE(receivedData.toString(), QString("Hello World"));
    }

    void testMultipleSubscribers()
    {
        int subscriberCount = 0;
        
        for (int i = 0; i < 5; ++i) {
            m_eventBus->subscribe("multi/topic", this, &TestEventBus::onMessage);
        }
        
        subscriberCount = m_eventBus->getSubscriberCount("multi/topic");
        QVERIFY(subscriberCount >= 5);
    }

    void testUnsubscribe()
    {
        m_eventBus->unsubscribeAll(this);
        
        int count = m_eventBus->getSubscriberCount("test/topic");
        QCOMPARE(count, 0);
    }

private slots:
    void onMessage(const QVariant& data)
    {
        m_lastData = data;
    }

private:
    EventBus* m_eventBus;
    QVariant m_lastData;
};

QTEST_MAIN(TestEventBus)
#include "test_eventbus.moc"
