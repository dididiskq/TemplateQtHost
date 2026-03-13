#include "ThreadManager.h"
#include "WorkerThread.h"
#include <QCoreApplication>
#include <QThread>
#include <QDebug>
#include <QDateTime>
const int ThreadManager::DEFAULT_THREAD_COUNT = -1;
const int ThreadManager::MAX_QUEUE_SIZE = 10000;

ThreadManager::ThreadManager(QObject* parent)
    : QObject(parent)
    , m_maxThreadCount(DEFAULT_THREAD_COUNT)
{
}

ThreadManager::~ThreadManager()
{
    shutdown();
}

void ThreadManager::initialize(int threadCount)
{
    if (threadCount == DEFAULT_THREAD_COUNT)
    {
        m_maxThreadCount = QThread::idealThreadCount();
    }
    else
    {
        m_maxThreadCount = qMax(1, threadCount);
    }

    m_workerThreads.reserve(m_maxThreadCount);

    for (int i = 0; i < m_maxThreadCount; ++i)
    {
        auto worker = std::make_shared<WorkerThread>(i);

        connect(worker.get(), &WorkerThread::threadStarted,
                this, [this, i]()
        {
            emit threadStarted(i);
        });
        connect(worker.get(), &WorkerThread::threadFinished,
                this, [this, i]()
        {
            emit threadFinished(i);
        });
        connect(worker.get(), &WorkerThread::taskCompleted,
                this, [this](int taskId)
        {
            m_activeTaskCount.fetchAndAddRelaxed(-1);
            emit taskCompleted(taskId);
        });
        connect(worker.get(), &WorkerThread::errorOccurred,
                this, &ThreadManager::errorOccurred);

        m_workerThreads.append(worker);
        worker->start();
    }

    qDebug() << "ThreadManager initialized with" << m_maxThreadCount << "worker threads";
}

void ThreadManager::shutdown()
{
    if (m_shutdown.fetchAndStoreRelaxed(true))
    {
        return;
    }

    m_waitCondition.wakeAll();

    for (auto& worker : m_workerThreads)
    {
        worker->stop();
    }

    for (auto& worker : m_workerThreads)
    {
        if (worker->isRunning())
        {
            worker->wait(5000);
        }
    }

    m_workerThreads.clear();

    qDebug() << "ThreadManager shutdown complete";
}

void ThreadManager::postTask(std::function<void()> task, int priority)
{
    if (m_shutdown.loadRelaxed())
    {
        qWarning() << "Cannot post task: ThreadManager is shutting down";
        return;
    }

    Task newTask;
    newTask.function = std::move(task);
    newTask.priority = priority;
    newTask.id = m_nextTaskId.fetchAndAddRelaxed(1);
    newTask.executeTime = 0;

    {
        QMutexLocker locker(&m_queueMutex);

        if (m_taskQueue.size() >= MAX_QUEUE_SIZE)
        {
            qWarning() << "Task queue is full, dropping task";
            return;
        }

        m_taskQueue.enqueue(newTask);
    }

    m_waitCondition.wakeOne();
}

void ThreadManager::postTaskDelayed(std::function<void()> task, int delayMs)
{
    if (m_shutdown.loadRelaxed())
    {
        return;
    }

    Task newTask;
    newTask.function = std::move(task);
    newTask.priority = 0;
    newTask.id = m_nextTaskId.fetchAndAddRelaxed(1);
    newTask.executeTime = QDateTime::currentMSecsSinceEpoch() + delayMs;

    {
        QMutexLocker locker(&m_queueMutex);

        if (m_taskQueue.size() >= MAX_QUEUE_SIZE)
        {
            qWarning() << "Task queue is full, dropping delayed task";
            return;
        }

        m_taskQueue.enqueue(newTask);
    }

    m_waitCondition.wakeOne();
}

int ThreadManager::getThreadCount() const
{
    return m_workerThreads.size();
}

int ThreadManager::getActiveThreadCount() const
{
    int count = 0;
    for (const auto& worker : m_workerThreads)
    {
        if (worker->isRunning() && !worker->isIdle())
        {
            ++count;
        }
    }
    return count;
}

int ThreadManager::getPendingTaskCount() const
{
    QMutexLocker locker(&m_queueMutex);
    return m_taskQueue.size();
}

WorkerThread* ThreadManager::getWorkerThread(int index)
{
    if (index < 0 || index >= m_workerThreads.size())
    {
        return m_workerThreads.isEmpty() ? nullptr : m_workerThreads.first().get();
    }
    return m_workerThreads[index].get();
}

ThreadManager::Task ThreadManager::takeNextTask()
{
    QMutexLocker locker(&m_queueMutex);

    if (m_taskQueue.isEmpty())
    {
        return Task{};
    }

    qint64 now = QDateTime::currentMSecsSinceEpoch();

    for (int i = 0; i < m_taskQueue.size(); ++i)
    {
        Task& task = m_taskQueue[i];
        if (task.executeTime == 0 || task.executeTime <= now)
        {
            Task result = m_taskQueue.takeAt(i);
            return result;
        }
    }

    return Task{};
}

bool ThreadManager::hasPendingTasks() const
{
    QMutexLocker locker(&m_queueMutex);
    return !m_taskQueue.isEmpty();
}

void ThreadManager::scheduleNextTask()
{
    m_waitCondition.wakeOne();
}
