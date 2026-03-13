#include "SerialTool.h"
#include "ui_SerialTool.h"
#include <QMessageBox>
#include <QFileDialog>
#include <QTextCursor>
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QSerialPort>
#include <QSerialPortInfo>
#include <QScrollBar>

SerialTool::SerialTool(QWidget* parent)
    : QMainWindow(parent)
    , m_ui(new Ui::SerialTool)
    , m_serialComm(nullptr)
    , m_modbusProtocol(nullptr)
    , m_frameParser(nullptr)
    , m_logger(nullptr)
    , m_serialConnected(false)
    , m_txBytes(0)
    , m_rxBytes(0)
    , m_errorCount(0)
    , m_timerSend(nullptr)
    , m_currentSeq(0)
{
    m_ui->setupUi(this);
    m_logger = LogManager::instance();
    m_modbusProtocol = new ModbusRTUProtocol(this);
    setupUi();
    setupConnections();
    scanPorts();

    logInfo("SerialTool initialized");
}

SerialTool::~SerialTool()
{
    if (m_serialConnected && m_serialComm)
    {
        m_serialComm->disconnect();
    }
    delete m_ui;
}

void SerialTool::initialize()
{
    logInfo("SerialTool starting");

    // 初始化协议解析器（使用 HCIU 协议）
    initializeProtocolParser();
}

void SerialTool::initializeProtocolParser()
{
    // 创建 HCIU 协议帧解析器
    m_frameParser = QSharedPointer<HCIUProtocolFrameParser>::create();

    if (m_serialComm)
    {
        // 设置协议解析器
        m_serialComm->setFrameParser(m_frameParser);

        // 启用基于协议格式的分包（强制使用，不再使用帧间隔超时）
        m_serialComm->setProtocolBasedParsing(true);

        logInfo("HCIU Protocol parser initialized - Protocol-based parsing enabled");
    }
}

void SerialTool::setupUi()
{
    m_ui->comboBox_baud->setCurrentText("9600");
    m_ui->comboBox_databits->setCurrentText("8");
    m_ui->comboBox_parity->setCurrentText("None");
    m_ui->comboBox_stopbits->setCurrentText("1");

    m_ui->spinBox_slaveAddr->setValue(1);
    m_ui->spinBox_startAddr->setValue(0);
    m_ui->spinBox_quantity->setValue(1);

    m_ui->plainTextEdit_receive->setPlaceholderText("等待接收数据...");

    m_timerSend = new QTimer(this);
    m_timerSend->setSingleShot(false);
    connect(m_timerSend, &QTimer::timeout, this, &SerialTool::onTimerSend);

    connect(m_ui->comboBox_function, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &SerialTool::onFunctionCodeChanged);

    onFunctionCodeChanged(0);
}

void SerialTool::setupConnections()
{
    connect(m_ui->button_openClose, &QPushButton::clicked,
            this, &SerialTool::onOpenCloseClicked);

    connect(m_ui->button_send, &QPushButton::clicked,
            this, &SerialTool::onSendClicked);

    connect(m_ui->button_sendCustom, &QPushButton::clicked,
            this, &SerialTool::onSendCustomClicked);

    connect(m_ui->button_clear, &QPushButton::clicked,
            this, &SerialTool::onClearClicked);

    connect(m_ui->button_save, &QPushButton::clicked,
            this, &SerialTool::onSaveClicked);

    connect(m_ui->button_clearStats, &QPushButton::clicked,
            this, &SerialTool::onClearStatsClicked);
}

void SerialTool::scanPorts()
{
    m_ui->comboBox_port->clear();
    QList<QSerialPortInfo> ports = SerialCommunication::getAvailablePorts();

    if (ports.isEmpty())
    {
        m_ui->comboBox_port->addItem("无可用串口");
        m_ui->button_openClose->setEnabled(false);
        logInfo("No serial ports available");
        return;
    }

    m_ui->button_openClose->setEnabled(true);
    for (const QSerialPortInfo& port : ports)
    {
        QString portInfo = QString("%1 - %2").arg(port.portName()).arg(port.description());
        m_ui->comboBox_port->addItem(portInfo, port.portName());
    }

    logInfo(QString("Found %1 serial ports").arg(ports.size()));
}

void SerialTool::onScanPorts()
{
    scanPorts();
}

void SerialTool::onOpenCloseClicked()
{
    if (!m_serialConnected)
    {
        if (!m_serialComm)
        {
            m_serialComm = new SerialCommunication(this);
            // 不再设置帧超时，完全使用协议格式分包
            // m_serialComm->setFrameTimeout(50);  // 已弃用

            connect(m_serialComm, &SerialCommunication::connectionStatusChanged,
                    this, &SerialTool::onConnectionStatusChanged);
            connect(m_serialComm, &SerialCommunication::dataReceived,
                    this, &SerialTool::onDataReceived);
            connect(m_serialComm, &SerialCommunication::frameReceived,
                    this, &SerialTool::onFrameReceived);
            connect(m_serialComm, &SerialCommunication::errorOccurred,
                    this, &SerialTool::onErrorOccurred);
            connect(m_serialComm, &SerialCommunication::bytesWritten,
                    this, &SerialTool::onBytesWritten);
            connect(m_serialComm, &SerialCommunication::bytesReceived,
                    this, &SerialTool::onBytesReceived);

            // 初始化协议解析器
            initializeProtocolParser();
        }

        QString portName = m_ui->comboBox_port->currentData().toString();
        int baudRate = m_ui->comboBox_baud->currentText().toInt();
        int dataBits = m_ui->comboBox_databits->currentText().toInt();
        QString parityStr = m_ui->comboBox_parity->currentText();
        QString stopBitsStr = m_ui->comboBox_stopbits->currentText();

        QSerialPort::Parity parity;
        if (parityStr == "None") parity = QSerialPort::NoParity;
        else if (parityStr == "Odd") parity = QSerialPort::OddParity;
        else if (parityStr == "Even") parity = QSerialPort::EvenParity;
        else parity = QSerialPort::NoParity;

        QSerialPort::StopBits stopBits;
        if (stopBitsStr == "1") stopBits = QSerialPort::OneStop;
        else if (stopBitsStr == "1.5") stopBits = QSerialPort::OneAndHalfStop;
        else if (stopBitsStr == "2") stopBits = QSerialPort::TwoStop;
        else stopBits = QSerialPort::OneStop;

        m_serialComm->setPortName(portName);
        m_serialComm->setBaudRate(baudRate);
        m_serialComm->setDataBits(dataBits);
        m_serialComm->setParity(static_cast<int>(parity));
        m_serialComm->setStopBits(static_cast<int>(stopBits));

        if (m_serialComm->_connect())
        {
            m_serialConnected = true;
            m_ui->button_openClose->setText("关闭串口");
            m_ui->label_status->setText("状态：已连接 ●");
            m_ui->label_status->setStyleSheet("color: green; font-weight: bold;");
            m_ui->comboBox_port->setEnabled(false);
            m_ui->comboBox_baud->setEnabled(false);
            m_ui->comboBox_databits->setEnabled(false);
            m_ui->comboBox_parity->setEnabled(false);
            m_ui->comboBox_stopbits->setEnabled(false);

            logInfo(QString("Serial port %1 opened at %2 baud").arg(portName).arg(baudRate));
        }
        else
        {
            QMessageBox::critical(this, "错误", "无法打开串口：" + m_serialComm->getConnectionInfo());
            logError(QString("Failed to open serial port %1").arg(portName));
        }
    }
    else
    {
        if (m_serialComm)
        {
            m_serialComm->disconnect();
            m_serialConnected = false;
            m_ui->button_openClose->setText("打开串口");
            m_ui->label_status->setText("状态：未连接 ○");
            m_ui->label_status->setStyleSheet("color: red;");
            m_ui->comboBox_port->setEnabled(true);
            m_ui->comboBox_baud->setEnabled(true);
            m_ui->comboBox_databits->setEnabled(true);
            m_ui->comboBox_parity->setEnabled(true);
            m_ui->comboBox_stopbits->setEnabled(true);

            logInfo("Serial port closed");
        }
    }
}

void SerialTool::onConnectionStatusChanged(bool connected)
{
    logInfo(QString("Connection status changed: %1").arg(connected ? "connected" : "disconnected"));
}

void SerialTool::onSendClicked()
{
    if (!m_serialConnected || !m_serialComm)
    {
        QMessageBox::warning(this, "警告", "串口未连接");
        return;
    }

    QByteArray frame = buildModbusFrame();
    if (frame.isEmpty())
    {
        return;
    }

    if (m_serialComm->send(frame))
    {
        displayReceivedData(frame, false);
        logDebug(QString("Modbus frame sent: %1").arg(frame.toHex(' ').toUpper()));
    }
    else
    {
        QMessageBox::critical(this, "错误", "发送失败");
        logError("Failed to send Modbus frame");
    }
}

void SerialTool::onSendCustomClicked()
{
    if (!m_serialConnected || !m_serialComm)
    {
        QMessageBox::warning(this, "警告", "串口未连接");
        return;
    }

    QString input = m_ui->plainTextEdit_send->toPlainText();
    if (input.isEmpty())
    {
        return;
    }

    QByteArray data;
    if (m_ui->checkBox_hexSend->isChecked())
    {
        data = parseHexInput(input);
    }
    else
    {
        data = input.toUtf8();
    }

    if (data.isEmpty())
    {
        QMessageBox::warning(this, "警告", "无效的数据格式");
        return;
    }

    if (m_serialComm->send(data))
    {
        displayReceivedData(data, false);
        logDebug(QString("Custom data sent: %1").arg(data.toHex(' ').toUpper()));
    }
    else
    {
        QMessageBox::critical(this, "错误", "发送失败");
    }
}

QByteArray SerialTool::buildModbusFrame()
{
    quint8 slaveAddr = m_ui->spinBox_slaveAddr->value();
    int funcIndex = m_ui->comboBox_function->currentIndex();
    ModbusFunctionCode funcCode = m_functionCodeMap.value(funcIndex, ModbusFunctionCode::ReadHoldingRegisters);
    quint16 startAddr = m_ui->spinBox_startAddr->value();
    quint16 quantity = m_ui->spinBox_quantity->value();

    switch (funcCode)
    {
        case ModbusFunctionCode::ReadCoils:
            return m_modbusProtocol->buildReadCoilsRequest(slaveAddr, startAddr, quantity);

        case ModbusFunctionCode::ReadDiscreteInputs:
            return m_modbusProtocol->buildReadDiscreteInputsRequest(slaveAddr, startAddr, quantity);

        case ModbusFunctionCode::ReadHoldingRegisters:
            return m_modbusProtocol->buildReadHoldingRegistersRequest(slaveAddr, startAddr, quantity);

        case ModbusFunctionCode::ReadInputRegisters:
            return m_modbusProtocol->buildReadInputRegistersRequest(slaveAddr, startAddr, quantity);

        case ModbusFunctionCode::WriteSingleCoil:
            {
                QString dataStr = m_ui->lineEdit_data->text();
                bool value = (dataStr.trimmed() == "1" || dataStr.trimmed() == "FF00" ||
                              dataStr.trimmed() == "0xFF00" || dataStr.trimmed() == "true");
                return m_modbusProtocol->buildWriteSingleCoilRequest(slaveAddr, startAddr, value);
            }

        case ModbusFunctionCode::WriteSingleRegister:
            {
                QString dataStr = m_ui->lineEdit_data->text();
                quint16 value = dataStr.toUShort(nullptr, 16);
                return m_modbusProtocol->buildWriteSingleRegisterRequest(slaveAddr, startAddr, value);
            }

        default:
            QMessageBox::warning(this, "警告", "不支持的功能码");
            return QByteArray();
    }
}

void SerialTool::onDataReceived(const QByteArray& data)
{
    m_rxBytes += data.size();
    updateStatistics();
}

void SerialTool::onFrameReceived(const QByteArray& frame)
{
    if (frame.isEmpty()) return;

    displayReceivedData(frame, true);

    // 使用 HCIU 协议解析器验证和解析
    if (m_frameParser)
    {
        if (m_frameParser->validateFrame(frame))
        {
            // 解析 HCIU 帧字段
            quint8 inf = m_frameParser->getINF(frame);
            quint8 seq = m_frameParser->getSEQ(frame);
            quint8 dlen = m_frameParser->getDLEN(frame);
            QByteArray data = m_frameParser->getDATA(frame);

            QString info = QString("HCIU Frame - INF:0x%1 SEQ:0x%2 DLEN:%3 DATA:[%4]")
                           .arg(inf, 2, 16, QChar('0'))
                           .arg(seq, 2, 16, QChar('0'))
                           .arg(dlen)
                           .arg(data.toHex(' ').toUpper());

            logInfo(info);

            // 根据 INF 类型处理
            if (inf == HCIUCommand::RSP_ACK)
            {
                logInfo(QString("Command ACK, SEQ: 0x%1").arg(seq, 2, 16, QChar('0')));
            }
            else if (inf == HCIUCommand::RSP_NACK)
            {
                logError(QString("Command NACK, SEQ: 0x%1").arg(seq, 2, 16, QChar('0')));
            }

            logDebug(QString("HCIU frame validated and parsed successfully"));
        }
        else
        {
            logError("HCIU frame validation failed - BCC check error or invalid STX");
        }
    }
    else
    {
        logError("Protocol parser not initialized");
    }
}

void SerialTool::onErrorOccurred(int code, const QString& message)
{
    m_errorCount++;
    updateStatistics();

    QMessageBox::critical(this, "串口错误", message);
    logError(QString("Error %1: %2").arg(code).arg(message));
}

void SerialTool::onBytesWritten(qint64 bytes)
{
    m_txBytes += bytes;
    updateStatistics();
}

void SerialTool::onBytesReceived(qint64 bytes)
{
    m_rxBytes += bytes;
    updateStatistics();
}

void SerialTool::onTimerSend()
{
    if (m_ui->checkBox_timerSend->isChecked())
    {
        onSendCustomClicked();
    }
}

void SerialTool::onClearClicked()
{
    m_ui->plainTextEdit_receive->clear();
    logInfo("Receive buffer cleared");
}

void SerialTool::onSaveClicked()
{
    QString fileName = QFileDialog::getSaveFileName(this, "保存数据", "", "Text Files (*.txt);;All Files (*)");
    if (fileName.isEmpty()) return;

    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly))
    {
        QMessageBox::critical(this, "错误", "无法保存文件：" + file.errorString());
        return;
    }

    QTextStream out(&file);
    out << m_ui->plainTextEdit_receive->toPlainText();
    file.close();

    logInfo(QString("Data saved to %1").arg(fileName));
}

void SerialTool::onClearStatsClicked()
{
    m_txBytes = 0;
    m_rxBytes = 0;
    m_errorCount = 0;
    updateStatistics();
    logInfo("Statistics cleared");
}

void SerialTool::onFunctionCodeChanged(int index)
{
    m_functionCodeMap.clear();

    m_functionCodeMap[0] = ModbusFunctionCode::ReadHoldingRegisters;
    m_functionCodeMap[1] = ModbusFunctionCode::ReadInputRegisters;
    m_functionCodeMap[2] = ModbusFunctionCode::ReadCoils;
    m_functionCodeMap[3] = ModbusFunctionCode::ReadDiscreteInputs;
    m_functionCodeMap[4] = ModbusFunctionCode::WriteSingleRegister;
    m_functionCodeMap[5] = ModbusFunctionCode::WriteSingleCoil;
    m_functionCodeMap[6] = ModbusFunctionCode::WriteMultipleRegisters;
    m_functionCodeMap[7] = ModbusFunctionCode::WriteMultipleCoils;

    ModbusFunctionCode currentFunc = m_functionCodeMap.value(index);

    bool isWriteOperation = (currentFunc == ModbusFunctionCode::WriteSingleRegister ||
                             currentFunc == ModbusFunctionCode::WriteSingleCoil ||
                             currentFunc == ModbusFunctionCode::WriteMultipleRegisters ||
                             currentFunc == ModbusFunctionCode::WriteMultipleCoils);

    m_ui->lineEdit_data->setEnabled(isWriteOperation);

    if (currentFunc == ModbusFunctionCode::WriteMultipleRegisters ||
            currentFunc == ModbusFunctionCode::WriteMultipleCoils)
    {
        m_ui->label_quantity->setEnabled(true);
        m_ui->spinBox_quantity->setEnabled(true);
    }
    else
    {
        m_ui->label_quantity->setEnabled(true);
        m_ui->spinBox_quantity->setEnabled(true);
    }
}

void SerialTool::displayReceivedData(const QByteArray& data, bool isReceived)
{
    bool hexDisplay = m_ui->checkBox_hexDisplay->isChecked();
    bool showTimestamp = m_ui->checkBox_timestamp->isChecked();
    bool autoScroll = m_ui->checkBox_autoscroll->isChecked();

    QString timestamp = showTimestamp ? formatTimestamp() + " " : "";
    QString prefix = isReceived ? "接收：" : "发送：";
    QString color = isReceived ? "blue" : "green";

    QString displayText;
    if (hexDisplay)
    {
        displayText = data.toHex(' ').toUpper();
    }
    else
    {
        displayText = QString::fromUtf8(data);
    }

    QString html = QString("<span style='color: gray;'>%1</span>"
                           "<span style='color: %1; font-weight: bold;'>%2</span>"
                           "%3<br>").arg(color).arg(prefix).arg(displayText);

    if (showTimestamp)
    {
        html = QString("<span style='color: gray;'>%1</span>").arg(timestamp) + html;
    }

    QTextCursor cursor(m_ui->plainTextEdit_receive->document());
    cursor.movePosition(QTextCursor::End);
    cursor.insertHtml(html);

    if (autoScroll)
    {
        m_ui->plainTextEdit_receive->verticalScrollBar()->setValue(
            m_ui->plainTextEdit_receive->verticalScrollBar()->maximum());
    }
}

void SerialTool::updateStatistics()
{
    m_ui->label_txStat->setText(QString("发送：%1 字节").arg(m_txBytes));
    m_ui->label_rxStat->setText(QString("接收：%1 字节").arg(m_rxBytes));
    m_ui->label_errorStat->setText(QString("错误：%1 次").arg(m_errorCount));
}

QString SerialTool::formatTimestamp()
{
    return QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
}

QByteArray SerialTool::parseHexInput(const QString& input)
{
    QByteArray result;
    QStringList parts = input.split(QRegularExpression("[\\s,]+"), Qt::SkipEmptyParts);

    for (const QString& part : parts)
    {
        bool ok;
        int value = part.toInt(&ok, 16);
        if (ok && value >= 0 && value <= 255)
        {
            result.append(static_cast<char>(value));
        }
    }

    return result;
}

void SerialTool::logInfo(const QString& message)
{
    if (m_logger)
    {
        m_logger->info(message);
    }
}

void SerialTool::logError(const QString& message)
{
    if (m_logger)
    {
        m_logger->error(message);
    }
}

void SerialTool::logDebug(const QString& message)
{
    if (m_logger)
    {
        m_logger->debug(message);
    }
}
