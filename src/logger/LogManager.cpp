#include "LogManager.h"
#include "LogRotator.h"
#include <QDir>
#include <QFileInfo>
#include <QtGlobal>
#include <QDebug>
#include <QStandardPaths>

const int LogManager::DEFAULT_MAX_FILE_SIZE_MB = 10;
const int LogManager::DEFAULT_MAX_BACKUP_COUNT = 5;
const int LogManager::MAX_QUEUE_SIZE = 10000;

static LogManager* g_logManager = nullptr;
static thread_local bool g_inLogHandler = false;  // 防止递归调用
static thread_local int g_logDepth = 0;           // 日志深度计数
static const int MAX_LOG_DEPTH = 3;               // 最大递归深度

/**
 * @brief Qt 消息处理器
 * 
 * 设计原则：
 * - 所有 Qt 日志宏（qDebug, qInfo, qWarning, qCritical）只输出到控制台
 * - 不写入日志文件，避免日志泛滥
 * - 只有显式使用 LogManager 才能写入日志文件
 */
void qtMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
    // 防止递归调用
    if (g_inLogHandler || g_logDepth >= MAX_LOG_DEPTH)
    {
        // 直接输出到 stderr，避免递归
        fprintf(stderr, "%s\n", qPrintable(msg));
        return;
    }

    // 根据消息类型设置颜色前缀
    const char* colorPrefix = "";
    const char* colorReset = "";
    
    // Windows 控制台颜色（如果支持）
#ifdef Q_OS_WIN
    colorPrefix = "";
    colorReset = "";
#else
    switch (type)
    {
        case QtDebugMsg:
        case QtInfoMsg:
            colorPrefix = "\033[36m";  // Cyan
            break;
        case QtWarningMsg:
            colorPrefix = "\033[33m";  // Yellow
            break;
        case QtCriticalMsg:
        case QtFatalMsg:
            colorPrefix = "\033[31m";  // Red
            break;
    }
    colorReset = "\033[0m";
#endif

    // 格式化输出到控制台
    QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz");
    QString typeName = "UNKNOWN";
    QString categoryName = context.category ? QString("[%1]").arg(context.category) : QString();
    
    switch (type)
    {
        case QtDebugMsg:
            typeName = "DEBUG";
            break;
        case QtInfoMsg:
            typeName = "INFO";
            break;
        case QtWarningMsg:
            typeName = "WARN";
            break;
        case QtCriticalMsg:
            typeName = "ERROR";
            break;
        case QtFatalMsg:
            typeName = "FATAL";
            break;
    }

    // 输出到控制台（带颜色）
    if (type == QtCriticalMsg || type == QtFatalMsg)
    {
        fprintf(stderr, "%s%s %s %s %s%s\n", 
                colorPrefix,
                qPrintable(timestamp),
                qPrintable(typeName),
                qPrintable(categoryName),
                qPrintable(msg),
                colorReset);
    }
    else
    {
        fprintf(stdout, "%s%s %s %s %s%s\n", 
                colorPrefix,
                qPrintable(timestamp),
                qPrintable(typeName),
                qPrintable(categoryName),
                qPrintable(msg),
                colorReset);
        fflush(stdout);
    }
}

void installQtMessageHandler()
{
    g_logManager = LogManager::instance();
    qInstallMessageHandler(qtMessageHandler);
}

LogManager::LogManager(QObject* parent)
    : QObject(parent)
    , m_rotator(nullptr)
    , m_writerThread(nullptr)
    , m_maxFileSizeBytes(DEFAULT_MAX_FILE_SIZE_MB * 1024 * 1024)
    , m_maxBackupCount(DEFAULT_MAX_BACKUP_COUNT)
{
}

LogManager::~LogManager()
{
    shutdown();
}

void LogManager::initialize(const QString& logPath,
                            LogLevel minLevel,
                            int maxFileSizeMB,
                            int maxBackupCount)
{
    if (m_initialized.loadRelaxed())
    {
        return;
    }

    m_logDirectory = logPath;
    m_maxFileSizeBytes = maxFileSizeMB * 1024 * 1024;
    m_maxBackupCount = maxBackupCount;
    m_minLogLevel.storeRelaxed(static_cast<int>(minLevel));

    ensureLogDirectory(logPath);

    m_rotator = new LogRotator(this);
    m_rotator->configure(logPath, maxFileSizeMB, maxBackupCount);

    if (m_asyncMode.loadRelaxed())
    {
        m_writerThread = new QThread(this);
        m_writerThread->setObjectName("LogWriterThread");
        m_writerThread->start();
    }

    QString fileName = generateFileName();
    QString filePath = QDir(logPath).filePath(fileName);

    m_logFile = new QFile(filePath);
    if (!m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
    {
        // 使用 fprintf，不触发 Qt 消息处理器
        fprintf(stderr, "Failed to open log file: %s\n", qPrintable(filePath));
        delete m_logFile;
        m_logFile = nullptr;
        return;
    }

    m_logStream = new QTextStream(m_logFile);
    m_initialized.storeRelaxed(true);

    // 使用 LogManager 记录启动日志
    log(LogLevel::Info, "LogManager initialized", "System");
    log(LogLevel::Info, QString("Logging to: %1").arg(filePath), "System");
}

void LogManager::setLogLevel(LogLevel level)
{
    m_minLogLevel.storeRelaxed(static_cast<int>(level));
}

void LogManager::setAsyncMode(bool enabled)
{
    m_asyncMode.storeRelaxed(enabled);
}

int LogManager::getPendingLogCount() const
{
    QMutexLocker locker(&m_queueMutex);
    return m_logQueue.size();
}

void LogManager::trace(const QString& message)
{
    log(LogLevel::Trace, message);
}

void LogManager::debug(const QString& message)
{
    log(LogLevel::Debug, message);
}

void LogManager::info(const QString& message)
{
    log(LogLevel::Info, message);
}

void LogManager::warning(const QString& message)
{
    log(LogLevel::Warning, message);
}

void LogManager::error(const QString& message)
{
    log(LogLevel::Error, message);
}

void LogManager::fatal(const QString& message)
{
    log(LogLevel::Fatal, message);
}

void LogManager::log(LogLevel level, const QString& message)
{
    log(level, message, QString());
}

void LogManager::log(LogLevel level, const QString& message, const QString& category)
{
    if (level < static_cast<LogLevel>(m_minLogLevel.loadRelaxed()) || !m_initialized.loadRelaxed())
    {
        return;
    }

    LogEntry entry;
    entry.level = level;
    entry.message = message;
    entry.category = category;
    entry.timestamp = QDateTime::currentDateTime();
    entry.threadName = QThread::currentThread()->objectName();
    entry.threadId = reinterpret_cast<quint64>(QThread::currentThreadId());

    if (m_asyncMode.loadRelaxed())
    {
        QMutexLocker locker(&m_queueMutex);
        
        if (m_logQueue.size() >= MAX_QUEUE_SIZE)
        {
            m_logQueue.dequeue();
        }
        
        m_logQueue.enqueue(entry);
        
        QMetaObject::invokeMethod(this, [this]() {
            processLogQueue();
        }, Qt::QueuedConnection);
    }
    else
    {
        writeLog(entry);
    }
}

void LogManager::processLogQueue()
{
    while (true)
    {
        LogEntry entry;
        {
            QMutexLocker locker(&m_queueMutex);
            if (m_logQueue.isEmpty())
            {
                break;
            }
            entry = m_logQueue.dequeue();
        }
        writeLog(entry);
    }
}

void LogManager::writeLog(const LogEntry& entry)
{
    if (!m_logStream || !m_initialized.loadRelaxed())
    {
        return;
    }

    QMutexLocker locker(&m_fileMutex);

    if (m_logFile && m_logFile->size() >= m_maxFileSizeBytes)
    {
        locker.unlock();
        
        if (m_rotator)
        {
            QString oldFile, newFile;
            m_rotator->rotate(oldFile, newFile);
            emit logRotationCompleted(oldFile, newFile);
        }
        
        locker.relock();
        
        if (m_logStream)
        {
            delete m_logStream;
            m_logStream = nullptr;
        }
        if (m_logFile)
        {
            delete m_logFile;
            m_logFile = nullptr;
        }

        QString fileName = generateFileName();
        QString filePath = QDir(m_logDirectory).filePath(fileName);

        m_logFile = new QFile(filePath);
        if (m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        {
            m_logStream = new QTextStream(m_logFile);
        }
    }

    if (m_logStream)
    {
        QString formatted = formatLogEntry(entry);
        *m_logStream << formatted << Qt::endl;
        m_logStream->flush();
    }
}

QString LogManager::formatLogEntry(const LogEntry& entry)
{
    QString timestamp = entry.timestamp.toString("yyyy-MM-dd HH:mm:ss.zzz");
    QString levelStr = levelToString(entry.level);
    QString threadInfo = entry.threadName.isEmpty() 
        ? QString("[%1]").arg(entry.threadId)
        : QString("[%1:%2]").arg(entry.threadName).arg(entry.threadId);
    
    QString categoryStr = entry.category.isEmpty() 
        ? QString() 
        : QString("[%1]").arg(entry.category);

    return QString("%1 %2 %3 %4 %5")
        .arg(timestamp)
        .arg(levelStr, 7)
        .arg(threadInfo, -20)
        .arg(categoryStr, -20)
        .arg(entry.message);
}

void LogManager::flush()
{
    if (m_asyncMode.loadRelaxed())
    {
        QMutexLocker locker(&m_queueMutex);
        while (!m_logQueue.isEmpty())
        {
            LogEntry entry = m_logQueue.dequeue();
            writeLog(entry);
        }
    }

    QMutexLocker locker(&m_fileMutex);
    if (m_logStream)
    {
        m_logStream->flush();
    }
}

void LogManager::shutdown()
{
    if (!m_initialized.fetchAndStoreRelaxed(false))
    {
        return;
    }

    flush();

    if (m_writerThread)
    {
        m_writerThread->quit();
        m_writerThread->wait(3000);
        delete m_writerThread;
        m_writerThread = nullptr;
    }

    if (m_logStream)
    {
        delete m_logStream;
        m_logStream = nullptr;
    }

    if (m_logFile)
    {
        delete m_logFile;
        m_logFile = nullptr;
    }

    if (m_rotator)
    {
        delete m_rotator;
        m_rotator = nullptr;
    }

    // 使用 fprintf 输出，不触发 Qt 消息处理器
    fprintf(stdout, "LogManager shutdown complete\n");
    fflush(stdout);
}

QString LogManager::levelToString(LogLevel level)
{
    switch (level)
    {
        case LogLevel::Trace:   return "TRACE";
        case LogLevel::Debug:   return "DEBUG";
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
        case LogLevel::Fatal:   return "FATAL";
        default:                return "UNKNOWN";
    }
}

LogLevel LogManager::stringToLevel(const QString& str)
{
    QString upper = str.toUpper();
    if (upper == "TRACE")   return LogLevel::Trace;
    if (upper == "DEBUG")   return LogLevel::Debug;
    if (upper == "INFO")    return LogLevel::Info;
    if (upper == "WARNING" || upper == "WARN") return LogLevel::Warning;
    if (upper == "ERROR")   return LogLevel::Error;
    if (upper == "FATAL")   return LogLevel::Fatal;
    return LogLevel::Info;
}

void LogManager::ensureLogDirectory(const QString& path)
{
    QDir dir(path);
    if (!dir.exists())
    {
        dir.mkpath(".");
    }
}

QString LogManager::generateFileName() const
{
    QString dateStr = QDateTime::currentDateTime().toString("yyyy-MM-dd");
    return QString("log_%1.txt").arg(dateStr);
}
