#pragma once

#include "AbstractCommunication.h"
#include <QList>
#include <QTimer>
#include <QByteArray>
#include <QSharedPointer>

QT_BEGIN_NAMESPACE
class QSerialPort;
class QSerialPortInfo;
QT_END_NAMESPACE

class ProtocolFrameParser;

class SerialCommunication : public AbstractCommunication
{
    Q_OBJECT

public:
    explicit SerialCommunication(QObject* parent = nullptr);
    ~SerialCommunication() override;

    bool _connect() override;
    void disconnect() override;
    bool isConnected() const override;

    bool send(const QByteArray& data, bool async = true) override;
    QByteArray receive(int timeout = 1000) override;

    QString getConnectionType() const override;
    QString getConnectionInfo() const override;

    void setPortName(const QString& portName) { setParameter("portName", portName); }
    void setBaudRate(int baudRate) { setParameter("baudRate", baudRate); }
    void setDataBits(int dataBits) { setParameter("dataBits", dataBits); }
    void setParity(int parity) { setParameter("parity", parity); }
    void setStopBits(int stopBits) { setParameter("stopBits", stopBits); }
    void setFlowControl(int flowControl) { setParameter("flowControl", flowControl); }

    void setReadTimeout(int timeout) { setParameter("readTimeout", timeout); }
    void setWriteTimeout(int timeout) { setParameter("writeTimeout", timeout); }
    void setRetryCount(int count) { setParameter("retryCount", count); }
    void setFrameTimeout(int timeout) { setParameter("frameTimeout", timeout); }
    
    int getReadTimeout() const { return m_parameters.value("readTimeout", 1000).toInt(); }
    int getWriteTimeout() const { return m_parameters.value("writeTimeout", 1000).toInt(); }
    int getRetryCount() const { return m_parameters.value("retryCount", 3).toInt(); }
    int getFrameTimeout() const { return m_parameters.value("frameTimeout", 50).toInt(); }

    // 协议解析器相关方法
    void setFrameParser(QSharedPointer<ProtocolFrameParser> parser);
    QSharedPointer<ProtocolFrameParser> frameParser() const { m_frameParser; }
    void setProtocolBasedParsing(bool enabled);
    bool isProtocolBasedParsing() const;

    bool sendWithRetry(const QByteArray& data, int maxRetries = 3);
    QByteArray receiveWithTimeout(int timeout = 1000);
    QByteArray receiveFrame();
    
    static QList<QSerialPortInfo> getAvailablePorts();

signals:
    void frameReceived(const QByteArray& frame);
    void frameTimeout();

private slots:
    void onReadyRead();
    void onFrameTimeout();

private:
    QSerialPort* m_serialPort;
    QByteArray m_receiveBuffer;
    QTimer* m_frameTimer;
    bool m_receivingFrame;
    
    QSharedPointer<ProtocolFrameParser> m_frameParser;
    bool m_protocolBasedParsing;
    
    void setupFrameDetection();
    void processProtocolBasedData();
};
