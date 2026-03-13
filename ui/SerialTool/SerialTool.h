#pragma once

#include <QMainWindow>
#include <QTimer>
#include <QMap>
#include <QSharedPointer>

#include "../../src/communication/SerialCommunication/SerialCommunication.h"
#include "../../src/protocol/ModbusRTU/ModbusRTUProtocol.h"
#include "../../src/protocol/HCIU/HCIUProtocolFrameParser.h"
#include "../../src/logger/LogManager.h"

namespace Ui { class SerialTool; }

class SerialTool : public QMainWindow
{
    Q_OBJECT

public:
    explicit SerialTool(QWidget* parent = nullptr);
    ~SerialTool() override;

    void initialize();

private slots:
    void onScanPorts();
    void onOpenCloseClicked();
    void onSendClicked();
    void onSendCustomClicked();
    void onConnectionStatusChanged(bool connected);
    void onDataReceived(const QByteArray& data);
    void onFrameReceived(const QByteArray& frame);
    void onErrorOccurred(int code, const QString& message);
    void onBytesWritten(qint64 bytes);
    void onBytesReceived(qint64 bytes);
    void onTimerSend();
    void onClearClicked();
    void onSaveClicked();
    void onClearStatsClicked();
    void onFunctionCodeChanged(int index);

private:
    Ui::SerialTool* m_ui;
    SerialCommunication* m_serialComm;
    ModbusRTUProtocol* m_modbusProtocol;
    QSharedPointer<HCIUProtocolFrameParser> m_frameParser;  // 协议帧解析器
    LogManager* m_logger;
    bool m_serialConnected;
    qint64 m_txBytes;
    qint64 m_rxBytes;
    int m_errorCount;
    QTimer* m_timerSend;
    QMap<int, ModbusFunctionCode> m_functionCodeMap;
    quint8 m_currentSeq;  // HCIU 协议序列号

    void setupUi();
    void setupConnections();
    void initializeProtocolParser();  // 初始化协议解析器
    void scanPorts();
    QByteArray buildModbusFrame();
    void displayReceivedData(const QByteArray& data, bool isReceived);
    void updateStatistics();
    QString formatTimestamp();
    QByteArray parseHexInput(const QString& input);
    void logInfo(const QString& message);
    void logError(const QString& message);
    void logDebug(const QString& message);
};
