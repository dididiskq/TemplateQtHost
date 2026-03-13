// 示例：在 SerialTool 中集成 HCIU 协议
// 修改 SerialTool.h 添加以下包含

#include "../../src/protocol/HCIU/HCIUProtocolFrameParser.h"

// 在 SerialTool 类中添加成员变量
class SerialTool : public QMainWindow
{
    // ... 其他代码 ...

private:
    // ... 其他成员 ...
    QSharedPointer<HCIUProtocolFrameParser> m_hciuParser;
    
    // ... 其他方法 ...
    
    // HCIU 协议相关方法
    void initializeHCIUProtocol();
    void sendHCIUCommand(quint8 command, quint8 seq, const QByteArray& data);
    void processHCIUFrame(const QByteArray& frame);
    quint8 getNextSequenceNumber();
    
    // 序列号管理
    quint8 m_currentSeq;
};

// 在 SerialTool.cpp 中实现

void SerialTool::initializeHCIUProtocol()
{
    // 创建 HCIU 协议解析器
    m_hciuParser = QSharedPointer<HCIUProtocolFrameParser>::create();
    
    if (m_serialComm) {
        m_serialComm->setFrameParser(m_hciuParser);
        m_serialComm->setProtocolBasedParsing(true);
    }
    
    m_currentSeq = 0;
    logInfo("HCIU Protocol initialized");
}

void SerialTool::onSendClicked()
{
    if (!m_serialConnected || !m_serialComm) {
        QMessageBox::warning(this, "警告", "串口未连接");
        return;
    }
    
    // 根据用户界面选择构建 HCIU 帧
    quint8 command = static_cast<quint8>(m_ui->spinBox_slaveAddr->value()); // 重用界面控件
    quint8 seq = getNextSequenceNumber();
    QString dataStr = m_ui->lineEdit_data->text();
    
    // 解析数据（假设是十六进制字符串）
    QByteArray data = parseHexInput(dataStr);
    
    QByteArray frame = HCIUProtocolFrameParser::buildFrame(command, seq, data);
    
    if (m_serialComm->send(frame)) {
        displayReceivedData(frame, false);
        logDebug(QString("HCIU frame sent: %1").arg(frame.toHex(' ').toUpper()));
    } else {
        QMessageBox::critical(this, "错误", "发送失败");
    }
}

void SerialTool::onFrameReceived(const QByteArray& frame)
{
    if (frame.isEmpty()) return;
    
    displayReceivedData(frame, true);
    
    // 使用 HCIU 解析器验证和解析
    if (m_hciuParser) {
        if (m_hciuParser->validateFrame(frame)) {
            processHCIUFrame(frame);
        } else {
            logError("HCIU frame validation failed");
        }
    }
}

void SerialTool::processHCIUFrame(const QByteArray& frame)
{
    quint8 inf = m_hciuParser->getINF(frame);
    quint8 seq = m_hciuParser->getSEQ(frame);
    quint8 dlen = m_hciuParser->getDLEN(frame);
    QByteArray data = m_hciuParser->getDATA(frame);
    
    QString info = QString("HCIU Frame - INF:0x%1, SEQ:0x%2, DLEN:%3, DATA:[%4]")
                   .arg(inf, 2, 16, QChar('0'))
                   .arg(seq, 2, 16, QChar('0'))
                   .arg(dlen)
                   .arg(data.toHex(' ').toUpper());
    
    logInfo(info);
    
    // 根据 INF 类型处理
    if (inf == HCIUCommand::RSP_ACK) {
        logInfo(QString("Command ACK, SEQ: 0x%1").arg(seq, 2, 16, QChar('0')));
    } else if (inf == HCIUCommand::RSP_NACK) {
        logError(QString("Command NACK, SEQ: 0x%1").arg(seq, 2, 16, QChar('0')));
    }
}

quint8 SerialTool::getNextSequenceNumber()
{
    quint8 seq = m_currentSeq;
    m_currentSeq = (m_currentSeq + 1) & 0xFF; // 限制在 0-255 范围内
    return seq;
}

// 在 initialize() 方法中调用
void SerialTool::initialize()
{
    setupUi();
    setupConnections();
    scanPorts();
    
    // 初始化 HCIU 协议
    initializeHCIUProtocol();
    
    logInfo("SerialTool initialized");
}