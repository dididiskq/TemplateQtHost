#include <QTest>
#include <QFile>
#include <QDir>
#include "LogManager.h"

class TestLogManager : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_logger = LogManager::instance();
        m_testLogPath = "test_logs";

        QDir().mkpath(m_testLogPath);

        m_logger->initialize(m_testLogPath, LogLevel::Debug, 1, 3);
    }

    void cleanupTestCase()
    {
        m_logger->shutdown();

        QDir(m_testLogPath).removeRecursively();
    }

    void testLogLevel()
    {
        m_logger->setLogLevel(LogLevel::Info);
        QCOMPARE(m_logger->getLogLevel(), LogLevel::Info);

        m_logger->setLogLevel(LogLevel::Debug);
    }

    void testLogMessages()
    {
        m_logger->trace("Trace message");
        m_logger->debug("Debug message");
        m_logger->info("Info message");
        m_logger->warning("Warning message");
        m_logger->error("Error message");

        QThread::msleep(100);

        m_logger->flush();
    }

    void testAsyncLogging()
    {
        m_logger->setAsyncMode(true);

        for (int i = 0; i < 100; ++i)
        {
            m_logger->info(QString("Async log message %1").arg(i));
        }

        QThread::msleep(200);

        m_logger->flush();

        QCOMPARE(m_logger->getPendingLogCount(), 0);
    }

private:
    LogManager* m_logger;
    QString m_testLogPath;
};

QTEST_MAIN(TestLogManager)
#include "test_logmanager.moc"
