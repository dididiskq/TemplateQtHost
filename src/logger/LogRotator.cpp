#include "LogRotator.h"
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QDebug>

const QString LogRotator::BASE_FILENAME = "log";

LogRotator::LogRotator(QObject* parent)
    : QObject(parent)
    , m_maxFileSizeBytes(10 * 1024 * 1024)
    , m_maxBackupCount(5)
{
}

LogRotator::~LogRotator()
{
}

void LogRotator::configure(const QString& logDirectory, int maxFileSizeMB, int maxBackupCount)
{
    m_logDirectory = logDirectory;
    m_maxFileSizeBytes = maxFileSizeMB * 1024 * 1024;
    m_maxBackupCount = qMax(1, maxBackupCount);
}

void LogRotator::rotate(QString& oldFile, QString& newFile)
{
    QDir dir(m_logDirectory);
    
    QString currentDate = QDateTime::currentDateTime().toString("yyyy-MM-dd");
    QString baseName = QString("%1_%2.txt").arg(BASE_FILENAME).arg(currentDate);
    QString currentFile = dir.filePath(baseName);
    
    oldFile = currentFile;
    newFile = currentFile;
    
    if (!QFile::exists(currentFile)) {
        return;
    }
    
    QFileInfo fileInfo(currentFile);
    if (fileInfo.size() < m_maxFileSizeBytes) {
        return;
    }
    
    QString backupName = QString("%1_%2_%3.txt")
        .arg(BASE_FILENAME)
        .arg(currentDate)
        .arg(QDateTime::currentDateTime().toString("HH-mm-ss-zzz"));
    QString backupFile = dir.filePath(backupName);
    
    if (QFile::rename(currentFile, backupFile)) {
        qDebug() << "Log rotated from" << currentFile << "to" << backupFile;
        oldFile = currentFile;
        newFile = backupFile;
        
        cleanupOldLogs();
    }
}

void LogRotator::cleanupOldLogs()
{
    QDir dir(m_logDirectory);
    
    QFileInfoList files = dir.entryInfoList(
        QStringList() << QString("%1_*.txt").arg(BASE_FILENAME),
        QDir::Files,
        QDir::Time
    );
    
    for (int i = m_maxBackupCount; i < files.size(); ++i) {
        if (QFile::remove(files[i].absoluteFilePath())) {
            qDebug() << "Removed old log file:" << files[i].absoluteFilePath();
        }
    }
}
