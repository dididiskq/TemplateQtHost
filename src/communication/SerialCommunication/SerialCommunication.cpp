#include "SerialCommunication.h"
#include <QMetaObject>
#include <QThread>
#include <QSerialPort>
#include <QSerialPortInfo>
#include "ProtocolFrameParser.h"

SerialCommunication::SerialCommunication(QObject* parent)
    : AbstractCommunication(parent)
    , m_serialPort(nullptr)
    , m_frameTimer(nullptr)
    , m_receivingFrame(false)
    , m_frameParser(nullptr)
    , m_protocolBasedParsing(false)
{
}

SerialCommunication::~SerialCommunication()
{
    disconnect();
}

bool SerialCommunication::_connect()
{
    if (m_connected)
    {
        return true;
    }

    if (!m_serialPort)
    {
        m_serialPort = new QSerialPort(this);
        setupFrameDetection();

        connect(m_serialPort, &QSerialPort::readyRead,
                this, &SerialCommunication::onReadyRead);

        connect(m_serialPort, QOverload<QSerialPort::SerialPortError>::of(&QSerialPort::errorOccurred),
                this, [this](QSerialPort::SerialPortError error)
        {
            if (error != QSerialPort::NoError)
            {
                QString msg = QString("Serial port error: %1").arg(m_serialPort->errorString());
                emit errorOccurred(static_cast<int>(error), msg);
            }
        });
    }

    QString portName = m_parameters.value("portName", "COM1").toString();
    int baudRate = m_parameters.value("baudRate", QSerialPort::Baud9600).toInt();

    m_serialPort->setPortName(portName);
    m_serialPort->setBaudRate(static_cast<QSerialPort::BaudRate>(baudRate));

    if (m_parameters.contains("dataBits"))
    {
        m_serialPort->setDataBits(static_cast<QSerialPort::DataBits>(
                                      m_parameters["dataBits"].toInt()));
    }

    if (m_parameters.contains("parity"))
    {
        m_serialPort->setParity(static_cast<QSerialPort::Parity>(
                                    m_parameters["parity"].toInt()));
    }

    if (m_parameters.contains("stopBits"))
    {
        m_serialPort->setStopBits(static_cast<QSerialPort::StopBits>(
                                      m_parameters["stopBits"].toInt()));
    }

    if (m_parameters.contains("flowControl"))
    {
        m_serialPort->setFlowControl(static_cast<QSerialPort::FlowControl>(
                                         m_parameters["flowControl"].toInt()));
    }

    if (!m_serialPort->open(QIODevice::ReadWrite))
    {
        emit errorOccurred(static_cast<int>(m_serialPort->error()),
                           m_serialPort->errorString());
        return false;
    }

    m_connected = true;
    emit connectionStatusChanged(true);
    return true;
}

void SerialCommunication::disconnect()
{
    if (m_serialPort && m_connected)
    {
        m_serialPort->close();
        m_connected = false;
        emit connectionStatusChanged(false);
    }
}

bool SerialCommunication::isConnected() const
{
    return m_connected && m_serialPort && m_serialPort->isOpen();
}

bool SerialCommunication::send(const QByteArray& data, bool async)
{
    if (!isConnected())
    {
        return false;
    }

    if (async)
    {
        qint64 bytesWrittenRes = m_serialPort->write(data);
        if (bytesWrittenRes > 0)
        {
            emit bytesWritten(bytesWrittenRes);
        }
        return bytesWrittenRes > 0;
    }
    else
    {
        m_serialPort->flush();
        qint64 bytesWrittenRes = m_serialPort->write(data);
        m_serialPort->waitForBytesWritten(1000);
        if (bytesWrittenRes > 0)
        {
            emit bytesWritten(bytesWrittenRes);
        }
        return bytesWrittenRes > 0;
    }
}

QByteArray SerialCommunication::receive(int timeout)
{
    if (!isConnected())
    {
        return QByteArray();
    }

    if (m_serialPort->waitForReadyRead(timeout))
    {
        QByteArray data = m_serialPort->readAll();
        emit bytesReceived(data.size());
        return data;
    }

    return QByteArray();
}

QString SerialCommunication::getConnectionType() const
{
    return "Serial";
}

QString SerialCommunication::getConnectionInfo() const
{
    if (!m_serialPort)
    {
        return "Not initialized";
    }

    return QString("Port: %1, Baud: %2, Connected: %3")
           .arg(m_serialPort->portName())
           .arg(m_serialPort->baudRate())
           .arg(m_connected ? "Yes" : "No");
}

QList<QSerialPortInfo> SerialCommunication::getAvailablePorts()
{
    return QSerialPortInfo::availablePorts();
}

void SerialCommunication::setupFrameDetection()
{
    if (!m_frameTimer)
    {
        m_frameTimer = new QTimer(this);
        m_frameTimer->setSingleShot(true);
        connect(m_frameTimer, &QTimer::timeout, this, &SerialCommunication::onFrameTimeout);
    }

    int frameTimeout = getFrameTimeout();
    m_frameTimer->setInterval(frameTimeout);
}



void SerialCommunication::onFrameTimeout()
{
    if (!m_receiveBuffer.isEmpty())
    {
        QByteArray frame = m_receiveBuffer;
        m_receiveBuffer.clear();
        m_receivingFrame = false;
        emit frameReceived(frame);
    }
}

bool SerialCommunication::sendWithRetry(const QByteArray& data, int maxRetries)
{
    int retries = 0;
    while (retries < maxRetries)
    {
        if (send(data, false))
        {
            return true;
        }
        retries++;
        if (retries < maxRetries)
        {
            QThread::msleep(100);
        }
    }
    return false;
}

QByteArray SerialCommunication::receiveWithTimeout(int timeout)
{
    if (!isConnected())
    {
        return QByteArray();
    }

    if (m_serialPort->waitForReadyRead(timeout))
    {
        QByteArray data = m_serialPort->readAll();
        emit bytesReceived(data.size());
        return data;
    }

    return QByteArray();
}

QByteArray SerialCommunication::receiveFrame()
{
    return m_receiveBuffer;
}

void SerialCommunication::setFrameParser(QSharedPointer<ProtocolFrameParser> parser)
{
    m_frameParser = parser;
}

void SerialCommunication::setProtocolBasedParsing(bool enabled)
{
    m_protocolBasedParsing = enabled;
}

bool SerialCommunication::isProtocolBasedParsing() const
{
    return m_protocolBasedParsing;
}

void SerialCommunication::processProtocolBasedData()
{
    if (!m_frameParser || m_receiveBuffer.isEmpty())
    {
        return;
    }

    // 查找帧头
    int headerPos = m_frameParser->findFrameHeader(m_receiveBuffer);
    if (headerPos < 0)
    {
        // 未找到帧头，清空缓冲区（避免垃圾数据积累）
        m_receiveBuffer.clear();
        return;
    }

    // 移除帧头之前的垃圾数据
    if (headerPos > 0)
    {
        m_receiveBuffer = m_receiveBuffer.mid(headerPos);
    }

    // 计算完整帧长度
    int frameLen = m_frameParser->frameLength(m_receiveBuffer);
    if (frameLen <= 0)
    {
        // 数据不足，继续接收
        return;
    }

    // 检查是否已收到完整帧
    if (m_receiveBuffer.size() < frameLen)
    {
        // 数据不足，继续接收
        return;
    }

    // 提取完整帧
    QByteArray frame = m_receiveBuffer.left(frameLen);
    m_receiveBuffer = m_receiveBuffer.mid(frameLen);

    // 验证帧
    if (m_frameParser->validateFrame(frame))
    {
        emit frameReceived(frame);

        // 继续处理缓冲区中的下一帧（处理粘包）
        if (!m_receiveBuffer.isEmpty())
        {
            processProtocolBasedData();
        }
    }
    else
    {
        // 帧验证失败，丢弃该帧
        qWarning() << "Frame validation failed, discarding frame";

        // 尝试从下一个字节重新解析
        if (!m_receiveBuffer.isEmpty())
        {
            m_receiveBuffer = m_receiveBuffer.mid(1);
            processProtocolBasedData();
        }
    }
}

void SerialCommunication::onReadyRead()
{
    if (!m_serialPort) return;

    QByteArray data = m_serialPort->readAll();
    m_receiveBuffer.append(data);

    emit dataReceived(data);
    emit bytesReceived(data.size());

    // 如果启用了基于协议的分包
    if (m_protocolBasedParsing && m_frameParser)
    {
        processProtocolBasedData();
        return;
    }

    // 否则使用帧间隔超时分包（原有逻辑）
    if (!m_receivingFrame)
    {
        m_receivingFrame = true;
        m_frameTimer->start();
    }
    else
    {
        m_frameTimer->stop();
        m_frameTimer->start();
    }
}
