#pragma once

#include <QObject>
#include <QQueue>
#include <QMutex>
#include <QMutexLocker>
#include <QWaitCondition>
#include <QThread>
#include <QVector>
#include <QAtomicInteger>
#include <functional>
#include <memory>
#include "../core/Singleton.h"

class WorkerThread;

class ThreadManager : public QObject, public Singleton<ThreadManager>
{
    Q_OBJECT

public:
    explicit ThreadManager(QObject* parent = nullptr);
    ~ThreadManager() override;

    void initialize(int threadCount = -1);
    void shutdown();

    void postTask(std::function<void()> task, int priority = 0);
    void postTaskDelayed(std::function<void()> task, int delayMs);

    int getThreadCount() const;
    int getActiveThreadCount() const;
    int getPendingTaskCount() const;

    WorkerThread* getWorkerThread(int index = -1);

signals:
    void threadStarted(int threadId);
    void threadFinished(int threadId);
    void taskCompleted(int taskId);
    void errorOccurred(const QString& error);

private:
    struct Task {
        std::function<void()> function;
        int priority;
        int id;
        qint64 executeTime;
        
        bool operator<(const Task& other) const {
            if (priority != other.priority)
                return priority > other.priority;
            return executeTime < other.executeTime;
        }
    };

    void scheduleNextTask();
    Task takeNextTask();
    bool hasPendingTasks() const;

    QVector<std::shared_ptr<WorkerThread>> m_workerThreads;
    QQueue<Task> m_taskQueue;
    mutable QMutex m_queueMutex;
    QWaitCondition m_waitCondition;
    
    QAtomicInteger<int> m_nextTaskId{0};
    QAtomicInteger<int> m_activeTaskCount{0};
    QAtomicInteger<bool> m_shutdown{false};
    
    int m_maxThreadCount;
    static const int DEFAULT_THREAD_COUNT;
    static const int MAX_QUEUE_SIZE;
};
