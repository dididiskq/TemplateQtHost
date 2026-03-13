#include <QTest>
#include <QThread>
#include <QSignalSpy>
#include "../core/ThreadManager/ThreadManager.h"

class TestThreadManager : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_threadManager = ThreadManager::instance();
        m_threadManager->initialize(4);
    }

    void cleanupTestCase()
    {
        m_threadManager->shutdown();
    }

    void testInitialization()
    {
        QCOMPARE(m_threadManager->getThreadCount(), 4);
        QCOMPARE(m_threadManager->getPendingTaskCount(), 0);
    }

    void testPostTask()
    {
        QSignalSpy spy(m_threadManager, &ThreadManager::taskCompleted);
        
        m_threadManager->postTask([]() {
            qDebug() << "Task executed in thread:" << QThread::currentThread();
        });

        QThread::msleep(100);
        
        QCOMPARE(spy.count(), 1);
    }

    void testMultipleTasks()
    {
        int taskCount = 100;
        QAtomicInteger<int> completedTasks(0);
        
        for (int i = 0; i < taskCount; ++i) {
            m_threadManager->postTask([&completedTasks]() {
                completedTasks.ref();
                QThread::msleep(1);
            });
        }

        QThread::msleep(500);
        
        QCOMPARE(completedTasks.loadRelaxed(), taskCount);
    }

    void testTaskPriority()
    {
        QVector<int> executionOrder;
        QMutex mutex;
        
        m_threadManager->postTask([&]() {
            QMutexLocker locker(&mutex);
            executionOrder.append(1);
        }, 0);

        m_threadManager->postTask([&]() {
            QMutexLocker locker(&mutex);
            executionOrder.append(3);
        }, 10);

        m_threadManager->postTask([&]() {
            QMutexLocker locker(&mutex);
            executionOrder.append(2);
        }, 5);

        QThread::msleep(200);
        
        QCOMPARE(executionOrder.size(), 3);
        QCOMPARE(executionOrder[0], 3);
    }

private:
    ThreadManager* m_threadManager;
};

QTEST_MAIN(TestThreadManager)
#include "test_thread_manager.moc"
