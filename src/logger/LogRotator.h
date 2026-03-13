#pragma once

#include <QObject>
#include <QString>
#include <QDir>

class LogRotator : public QObject
{
    Q_OBJECT

public:
    explicit LogRotator(QObject* parent = nullptr);
    ~LogRotator() override;

    void configure(const QString& logDirectory, int maxFileSizeMB, int maxBackupCount);
    
    void rotate(QString& oldFile, QString& newFile);

private:
    void cleanupOldLogs();

    QString m_logDirectory;
    int m_maxFileSizeBytes;
    int m_maxBackupCount;
    
    static const QString BASE_FILENAME;
};
