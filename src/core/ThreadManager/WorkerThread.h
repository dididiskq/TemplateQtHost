#pragma once

#include <QThread>
#include <QAtomicInteger>
#include <QMutex>
#include <QMutexLocker>
#include <functional>

class WorkerThread : public QThread
{
    Q_OBJECT

public:
    explicit WorkerThread(int threadId, QObject* parent = nullptr);
    ~WorkerThread() override;

    void stop();
    bool isIdle() const;
    int getThreadId() const { return m_threadId; }

    void setTask(std::function<void()> task, int taskId);

signals:
    void threadStarted(int threadId);
    void threadFinished(int threadId);
    void taskCompleted(int taskId);
    void errorOccurred(const QString& error);

protected:
    void run() override;

private:
    int m_threadId;
    QAtomicInteger<bool> m_stopRequested{false};
    QAtomicInteger<bool> m_idle{true};
    
    mutable QMutex m_taskMutex;
    std::function<void()> m_currentTask;
    int m_currentTaskId = -1;
};
