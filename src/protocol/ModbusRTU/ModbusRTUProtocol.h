#pragma once

#include "../AbstractProtocol.h"
#include <QByteArray>
#include <QList>
#include <QMap>

enum class ModbusFunctionCode : quint8 {
    ReadCoils = 0x01,
    ReadDiscreteInputs = 0x02,
    ReadHoldingRegisters = 0x03,
    ReadInputRegisters = 0x04,
    WriteSingleCoil = 0x05,
    WriteSingleRegister = 0x06,
    WriteMultipleCoils = 0x0F,
    WriteMultipleRegisters = 0x10
};

enum class ModbusErrorCode : quint8 {
    NoError = 0x00,
    IllegalFunction = 0x01,
    IllegalDataAddress = 0x02,
    IllegalDataValue = 0x03,
    SlaveDeviceFailure = 0x04,
    Acknowledge = 0x05,
    SlaveDeviceBusy = 0x06,
    MemoryParityError = 0x08,
    GatewayPathUnavailable = 0x0A,
    GatewayTargetDeviceFailedToRespond = 0x0B
};

struct ModbusRTUFrame {
    quint8 slaveAddress;
    quint8 functionCode;
    QByteArray data;
    quint16 crc;
    
    ModbusRTUFrame() : slaveAddress(0), functionCode(0), crc(0) {}
};

class ModbusRTUProtocol : public AbstractProtocol
{
    Q_OBJECT

public:
    explicit ModbusRTUProtocol(QObject* parent = nullptr);
    ~ModbusRTUProtocol() override;

    QByteArray encode(const QVariantMap& data) override;
    QVariantMap decode(const QByteArray& data) override;
    bool validate(const QByteArray& data) override;

    QString getProtocolName() const override { return "Modbus RTU"; }
    int getProtocolVersion() const override { return 1; }

    quint16 calculateCRC16(const QByteArray& data) const;
    
    QByteArray buildReadCoilsRequest(quint8 slaveAddress, quint16 startAddress, quint16 quantity);
    QByteArray buildReadDiscreteInputsRequest(quint8 slaveAddress, quint16 startAddress, quint16 quantity);
    QByteArray buildReadHoldingRegistersRequest(quint8 slaveAddress, quint16 startAddress, quint16 quantity);
    QByteArray buildReadInputRegistersRequest(quint8 slaveAddress, quint16 startAddress, quint16 quantity);
    QByteArray buildWriteSingleCoilRequest(quint8 slaveAddress, quint16 address, bool value);
    QByteArray buildWriteSingleRegisterRequest(quint8 slaveAddress, quint16 address, quint16 value);
    QByteArray buildWriteMultipleCoilsRequest(quint8 slaveAddress, quint16 startAddress, const QList<bool>& values);
    QByteArray buildWriteMultipleRegistersRequest(quint8 slaveAddress, quint16 startAddress, const QList<quint16>& values);

    ModbusRTUFrame parseResponse(const QByteArray& data, bool& success, QString& errorMsg) const;
    QString errorCodeToString(ModbusErrorCode errorCode) const;

    static quint8 functionCodeToValue(ModbusFunctionCode fc);
    static ModbusFunctionCode valueToFunctionCode(quint8 value);

private:
    QByteArray appendCRC(const QByteArray& data) const;
    bool verifyCRC(const QByteArray& data) const;
    QVariantMap parseReadCoilsResponse(const QByteArray& data) const;
    QVariantMap parseReadRegistersResponse(const QByteArray& data) const;
    QVariantMap parseWriteSingleCoilResponse(const QByteArray& data) const;
    QVariantMap parseWriteSingleRegisterResponse(const QByteArray& data) const;
    QVariantMap parseWriteMultipleCoilsResponse(const QByteArray& data) const;
    QVariantMap parseWriteMultipleRegistersResponse(const QByteArray& data) const;
};
