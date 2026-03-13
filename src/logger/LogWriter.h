#pragma once

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QString>

class LogWriter : public QObject
{
    Q_OBJECT

public:
    explicit LogWriter(QObject* parent = nullptr);
    virtual ~LogWriter();

    virtual bool open(const QString& destination) = 0;
    virtual void close() = 0;
    virtual void write(const QString& message) = 0;
    virtual void flush() = 0;
    virtual bool isOpen() const = 0;
};

class FileLogWriter : public LogWriter
{
    Q_OBJECT

public:
    explicit FileLogWriter(QObject* parent = nullptr);
    ~FileLogWriter() override;

    bool open(const QString& filePath) override;
    void close() override;
    void write(const QString& message) override;
    void flush() override;
    bool isOpen() const override;

private:
    QFile m_file;
    QTextStream m_stream;
};

class ConsoleLogWriter : public LogWriter
{
    Q_OBJECT

public:
    explicit ConsoleLogWriter(QObject* parent = nullptr);
    ~ConsoleLogWriter() override;

    bool open(const QString& destination) override;
    void close() override;
    void write(const QString& message) override;
    void flush() override;
    bool isOpen() const override;

private:
    bool m_opened = true;
};
