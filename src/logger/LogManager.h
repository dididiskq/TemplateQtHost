#pragma once

#include <QObject>
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QMutex>
#include <QQueue>
#include <QAtomicInteger>
#include <QThread>
#include <functional>
#include "../core/Singleton.h"

enum class LogLevel {
    Trace = 0,
    Debug = 1,
    Info = 2,
    Warning = 3,
    Error = 4,
    Fatal = 5
};

class LogRotator;

class LogManager : public QObject, public Singleton<LogManager>
{
    Q_OBJECT

public:
    explicit LogManager(QObject* parent = nullptr);
    ~LogManager() override;

    void initialize(const QString& logPath = "logs",
                   LogLevel minLevel = LogLevel::Debug,
                   int maxFileSizeMB = 10,
                   int maxBackupCount = 5);

    void setLogLevel(LogLevel level);
    LogLevel getLogLevel() const { return static_cast<LogLevel>(m_minLogLevel.loadRelaxed()); }

    void trace(const QString& message);
    void debug(const QString& message);
    void info(const QString& message);
    void warning(const QString& message);
    void error(const QString& message);
    void fatal(const QString& message);

    void log(LogLevel level, const QString& message);
    void log(LogLevel level, const QString& message, const QString& category);

    void flush();
    void shutdown();

    static QString levelToString(LogLevel level);
    static LogLevel stringToLevel(const QString& str);

    void setAsyncMode(bool enabled);
    bool isAsyncMode() const { return m_asyncMode.loadRelaxed(); }

    int getPendingLogCount() const;

signals:
    void logWritten(const QString& message, LogLevel level);
    void logRotationCompleted(const QString& oldFile, const QString& newFile);

private:
    struct LogEntry {
        LogLevel level;
        QString message;
        QString category;
        QDateTime timestamp;
        QString threadName;
        quint64 threadId;
    };

    void writeLog(const LogEntry& entry);
    void processLogQueue();
    QString formatLogEntry(const LogEntry& entry);
    void ensureLogDirectory(const QString& path);
    QString generateFileName() const;

    QAtomicInteger<int> m_minLogLevel{static_cast<int>(LogLevel::Debug)};
    QAtomicInteger<bool> m_initialized{false};
    QAtomicInteger<bool> m_asyncMode{true};
    
    QFile* m_logFile = nullptr;
    QTextStream* m_logStream = nullptr;
    QMutex m_fileMutex;
    
    QQueue<LogEntry> m_logQueue;
    mutable QMutex m_queueMutex;
    
    LogRotator* m_rotator = nullptr;
    QThread* m_writerThread = nullptr;
    
    QString m_logDirectory;
    int m_maxFileSizeBytes;
    int m_maxBackupCount;
    
    static const int DEFAULT_MAX_FILE_SIZE_MB;
    static const int DEFAULT_MAX_BACKUP_COUNT;
    static const int MAX_QUEUE_SIZE;
};

void installQtMessageHandler();
