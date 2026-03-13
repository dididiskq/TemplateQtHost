#include "WorkerThread.h"
#include <QDebug>
#include <QException>

WorkerThread::WorkerThread(int threadId, QObject* parent)
    : QThread(parent)
    , m_threadId(threadId)
{
}

WorkerThread::~WorkerThread()
{
    stop();
    if (isRunning())
    {
        wait(3000);
    }
}

void WorkerThread::stop()
{
    m_stopRequested.storeRelaxed(true);
}

bool WorkerThread::isIdle() const
{
    return m_idle.loadRelaxed();
}

void WorkerThread::setTask(std::function<void()> task, int taskId)
{
    QMutexLocker locker(&m_taskMutex);
    m_currentTask = std::move(task);
    m_currentTaskId = taskId;
    m_idle.storeRelaxed(false);
}

void WorkerThread::run()
{
    qDebug() << "Worker thread" << m_threadId << "started";
    emit threadStarted(m_threadId);

    try
    {
        while (!m_stopRequested.loadRelaxed())
        {
            {
                QMutexLocker locker(&m_taskMutex);
                if (m_currentTask)
                {
                    auto task = std::move(m_currentTask);
                    int taskId = m_currentTaskId;
                    m_currentTask = nullptr;
                    m_currentTaskId = -1;
                    locker.unlock();

                    try
                    {
                        task();
                        emit taskCompleted(taskId);
                    }
                    catch (const QException& e)
                    {
                        QString error = QString("Exception in worker thread %1: %2")
                                        .arg(m_threadId).arg(e.what());
                        qCritical() << error;
                        emit errorOccurred(error);
                    }
                    catch (const std::exception& e)
                    {
                        QString error = QString("Exception in worker thread %1: %2")
                                        .arg(m_threadId).arg(e.what());
                        qCritical() << error;
                        emit errorOccurred(error);
                    }
                    catch (...)
                    {
                        QString error = QString("Unknown exception in worker thread %1")
                                        .arg(m_threadId);
                        qCritical() << error;
                        emit errorOccurred(error);
                    }

                    m_idle.storeRelaxed(true);
                    continue;
                }
            }

            m_idle.storeRelaxed(true);
            msleep(1);
        }
    }
    catch (...)
    {
        QString error = QString("Fatal exception in worker thread %1").arg(m_threadId);
        qCritical() << error;
        emit errorOccurred(error);
    }

    emit threadFinished(m_threadId);
    qDebug() << "Worker thread" << m_threadId << "finished";
}
