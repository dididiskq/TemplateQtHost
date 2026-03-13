#include "LogWriter.h"
#include <QDebug>

LogWriter::LogWriter(QObject* parent)
    : QObject(parent)
{
}

LogWriter::~LogWriter()
{
}

FileLogWriter::FileLogWriter(QObject* parent)
    : LogWriter(parent)
    , m_stream(&m_file)
{
}

FileLogWriter::~FileLogWriter()
{
    close();
}

bool FileLogWriter::open(const QString& filePath)
{
    if (m_file.isOpen()) {
        close();
    }

    m_file.setFileName(filePath);
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        qCritical() << "Failed to open log file:" << filePath;
        return false;
    }

    m_stream.setDevice(&m_file);
    // m_stream.setCodec("UTF-8");
    return true;
}

void FileLogWriter::close()
{
    if (m_file.isOpen()) {
        m_stream.flush();
        m_file.close();
    }
}

void FileLogWriter::write(const QString& message)
{
    if (m_file.isOpen()) {
        m_stream << message << Qt::endl;
    }
}

void FileLogWriter::flush()
{
    if (m_file.isOpen()) {
        m_stream.flush();
    }
}

bool FileLogWriter::isOpen() const
{
    return m_file.isOpen();
}

ConsoleLogWriter::ConsoleLogWriter(QObject* parent)
    : LogWriter(parent)
{
}

ConsoleLogWriter::~ConsoleLogWriter()
{
}

bool ConsoleLogWriter::open(const QString& destination)
{
    Q_UNUSED(destination);
    m_opened = true;
    return true;
}

void ConsoleLogWriter::close()
{
    m_opened = false;
}

void ConsoleLogWriter::write(const QString& message)
{
    if (m_opened) {
        qDebug() << qPrintable(message);
    }
}

void ConsoleLogWriter::flush()
{
}

bool ConsoleLogWriter::isOpen() const
{
    return m_opened;
}
