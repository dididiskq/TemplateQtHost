#include "ModbusRTUProtocol.h"
#include <QtDebug>
#include <QVariant>
#include <QList>

ModbusRTUProtocol::ModbusRTUProtocol(QObject* parent)
    : AbstractProtocol(parent)
{
}

ModbusRTUProtocol::~ModbusRTUProtocol()
{
}

quint8 ModbusRTUProtocol::functionCodeToValue(ModbusFunctionCode fc)
{
    return static_cast<quint8>(fc);
}

ModbusFunctionCode ModbusRTUProtocol::valueToFunctionCode(quint8 value)
{
    switch (value)
    {
        case 0x01:
            return ModbusFunctionCode::ReadCoils;
        case 0x02:
            return ModbusFunctionCode::ReadDiscreteInputs;
        case 0x03:
            return ModbusFunctionCode::ReadHoldingRegisters;
        case 0x04:
            return ModbusFunctionCode::ReadInputRegisters;
        case 0x05:
            return ModbusFunctionCode::WriteSingleCoil;
        case 0x06:
            return ModbusFunctionCode::WriteSingleRegister;
        case 0x0F:
            return ModbusFunctionCode::WriteMultipleCoils;
        case 0x10:
            return ModbusFunctionCode::WriteMultipleRegisters;
        default:
            return ModbusFunctionCode::ReadHoldingRegisters;
    }
}

quint16 ModbusRTUProtocol::calculateCRC16(const QByteArray& data) const
{
    quint16 crc = 0xFFFF;

    for (int i = 0; i < data.size(); ++i)
    {
        crc ^= static_cast<quint8>(data[i]);
        for (int j = 0; j < 8; ++j)
        {
            if (crc & 0x0001)
            {
                crc >>= 1;
                crc ^= 0xA001;
            }
            else
            {
                crc >>= 1;
            }
        }
    }

    return crc;
}

QByteArray ModbusRTUProtocol::appendCRC(const QByteArray& data) const
{
    quint16 crc = calculateCRC16(data);
    QByteArray result = data;
    result.append(static_cast<char>(crc & 0xFF));
    result.append(static_cast<char>((crc >> 8) & 0xFF));
    return result;
}

bool ModbusRTUProtocol::verifyCRC(const QByteArray& data) const
{
    if (data.size() < 2)
    {
        return false;
    }

    quint16 receivedCrc = (static_cast<quint8>(data[data.size() - 1]) << 8) |
                          static_cast<quint8>(data[data.size() - 2]);

    QByteArray dataWithoutCrc = data.left(data.size() - 2);
    quint16 calculatedCrc = calculateCRC16(dataWithoutCrc);

    return receivedCrc == calculatedCrc;
}

QByteArray ModbusRTUProtocol::encode(const QVariantMap& data)
{
    if (!data.contains("functionCode") || !data.contains("slaveAddress"))
    {
        emit protocolError(1, "Missing required fields: functionCode or slaveAddress");
        return QByteArray();
    }

    ModbusFunctionCode fc = valueToFunctionCode(data["functionCode"].toInt());
    quint8 slaveAddress = data["slaveAddress"].toUInt();

    QByteArray frame;
    frame.append(static_cast<char>(slaveAddress));

    switch (fc)
    {
        case ModbusFunctionCode::ReadCoils:
        case ModbusFunctionCode::ReadDiscreteInputs:
        case ModbusFunctionCode::ReadHoldingRegisters:
        case ModbusFunctionCode::ReadInputRegisters:
            {
                quint16 startAddress = data["startAddress"].toUInt();
                quint16 quantity = data["quantity"].toUInt();

                frame.append(static_cast<quint8>(fc));
                frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
                frame.append(static_cast<char>(startAddress & 0xFF));
                frame.append(static_cast<char>((quantity >> 8) & 0xFF));
                frame.append(static_cast<char>(quantity & 0xFF));
                break;
            }

        case ModbusFunctionCode::WriteSingleCoil:
            {
                quint16 address = data["address"].toUInt();
                bool value = data["value"].toBool();
                quint16 valueToSend = value ? 0xFF00 : 0x0000;

                frame.append(static_cast<quint8>(fc));
                frame.append(static_cast<char>((address >> 8) & 0xFF));
                frame.append(static_cast<char>(address & 0xFF));
                frame.append(static_cast<char>((valueToSend >> 8) & 0xFF));
                frame.append(static_cast<char>(valueToSend & 0xFF));
                break;
            }

        case ModbusFunctionCode::WriteSingleRegister:
            {
                quint16 address = data["address"].toUInt();
                quint16 value = data["value"].toUInt();

                frame.append(static_cast<quint8>(fc));
                frame.append(static_cast<char>((address >> 8) & 0xFF));
                frame.append(static_cast<char>(address & 0xFF));
                frame.append(static_cast<char>((value >> 8) & 0xFF));
                frame.append(static_cast<char>(value & 0xFF));
                break;
            }

        case ModbusFunctionCode::WriteMultipleCoils:
            {
                quint16 startAddress = data["startAddress"].toUInt();
                QList<bool> values = data["values"].value<QList<bool>>();
                quint16 quantity = values.size();
                quint8 byteCount = (quantity + 7) / 8;

                frame.append(static_cast<quint8>(fc));
                frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
                frame.append(static_cast<char>(startAddress & 0xFF));
                frame.append(static_cast<char>((quantity >> 8) & 0xFF));
                frame.append(static_cast<char>(quantity & 0xFF));
                frame.append(static_cast<char>(byteCount));

                quint8 byteValue = 0;
                for (int i = 0; i < quantity; ++i)
                {
                    if (values[i])
                    {
                        byteValue |= (1 << (i % 8));
                    }
                    if ((i % 8) == 7 || i == quantity - 1)
                    {
                        frame.append(static_cast<char>(byteValue));
                        byteValue = 0;
                    }
                }
                break;
            }

        case ModbusFunctionCode::WriteMultipleRegisters:
            {
                quint16 startAddress = data["startAddress"].toUInt();
                QList<quint16> values = data["values"].value<QList<quint16>>();
                quint16 quantity = values.size();
                quint8 byteCount = quantity * 2;

                frame.append(static_cast<quint8>(fc));
                frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
                frame.append(static_cast<char>(startAddress & 0xFF));
                frame.append(static_cast<char>((quantity >> 8) & 0xFF));
                frame.append(static_cast<char>(quantity & 0xFF));
                frame.append(static_cast<char>(byteCount));

                for (quint16 value : values)
                {
                    frame.append(static_cast<char>((value >> 8) & 0xFF));
                    frame.append(static_cast<char>(value & 0xFF));
                }
                break;
            }
    }

    return appendCRC(frame);
}

QVariantMap ModbusRTUProtocol::decode(const QByteArray& data)
{
    QVariantMap result;

    if (!validate(data))
    {
        result["error"] = true;
        result["errorMessage"] = "CRC validation failed";
        return result;
    }

    if (data.size() < 4)
    {
        result["error"] = true;
        result["errorMessage"] = "Frame too short";
        return result;
    }

    quint8 slaveAddress = static_cast<quint8>(data[0]);
    quint8 functionCode = static_cast<quint8>(data[1]);

    result["slaveAddress"] = slaveAddress;
    result["functionCode"] = functionCode;

    if (functionCode & 0x80)
    {
        quint8 errorCode = static_cast<quint8>(data[2]);
        result["error"] = true;
        result["errorCode"] = errorCode;
        result["errorMessage"] = errorCodeToString(static_cast<ModbusErrorCode>(errorCode));
        return result;
    }

    ModbusFunctionCode fc = valueToFunctionCode(functionCode);
    QByteArray payload = data.mid(2, data.size() - 4);

    switch (fc)
    {
        case ModbusFunctionCode::ReadCoils:
        case ModbusFunctionCode::ReadDiscreteInputs:
            return parseReadCoilsResponse(data);

        case ModbusFunctionCode::ReadHoldingRegisters:
        case ModbusFunctionCode::ReadInputRegisters:
            return parseReadRegistersResponse(data);

        case ModbusFunctionCode::WriteSingleCoil:
            return parseWriteSingleCoilResponse(data);

        case ModbusFunctionCode::WriteSingleRegister:
            return parseWriteSingleRegisterResponse(data);

        case ModbusFunctionCode::WriteMultipleCoils:
            return parseWriteMultipleCoilsResponse(data);

        case ModbusFunctionCode::WriteMultipleRegisters:
            return parseWriteMultipleRegistersResponse(data);

        default:
            result["error"] = true;
            result["errorMessage"] = "Unknown function code";
            return result;
    }
}

bool ModbusRTUProtocol::validate(const QByteArray& data)
{
    return verifyCRC(data);
}

QByteArray ModbusRTUProtocol::buildReadCoilsRequest(quint8 slaveAddress, quint16 startAddress, quint16 quantity)
{
    QByteArray frame;
    frame.append(static_cast<char>(slaveAddress));
    frame.append(static_cast<char>(ModbusFunctionCode::ReadCoils));
    frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(startAddress & 0xFF));
    frame.append(static_cast<char>((quantity >> 8) & 0xFF));
    frame.append(static_cast<char>(quantity & 0xFF));
    return appendCRC(frame);
}

QByteArray ModbusRTUProtocol::buildReadDiscreteInputsRequest(quint8 slaveAddress, quint16 startAddress, quint16 quantity)
{
    QByteArray frame;
    frame.append(static_cast<char>(slaveAddress));
    frame.append(static_cast<char>(ModbusFunctionCode::ReadDiscreteInputs));
    frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(startAddress & 0xFF));
    frame.append(static_cast<char>((quantity >> 8) & 0xFF));
    frame.append(static_cast<char>(quantity & 0xFF));
    return appendCRC(frame);
}

QByteArray ModbusRTUProtocol::buildReadHoldingRegistersRequest(quint8 slaveAddress, quint16 startAddress, quint16 quantity)
{
    QByteArray frame;
    frame.append(static_cast<char>(slaveAddress));
    frame.append(static_cast<char>(ModbusFunctionCode::ReadHoldingRegisters));
    frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(startAddress & 0xFF));
    frame.append(static_cast<char>((quantity >> 8) & 0xFF));
    frame.append(static_cast<char>(quantity & 0xFF));
    return appendCRC(frame);
}

QByteArray ModbusRTUProtocol::buildReadInputRegistersRequest(quint8 slaveAddress, quint16 startAddress, quint16 quantity)
{
    QByteArray frame;
    frame.append(static_cast<char>(slaveAddress));
    frame.append(static_cast<char>(ModbusFunctionCode::ReadInputRegisters));
    frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(startAddress & 0xFF));
    frame.append(static_cast<char>((quantity >> 8) & 0xFF));
    frame.append(static_cast<char>(quantity & 0xFF));
    return appendCRC(frame);
}

QByteArray ModbusRTUProtocol::buildWriteSingleCoilRequest(quint8 slaveAddress, quint16 address, bool value)
{
    QByteArray frame;
    quint16 valueToSend = value ? 0xFF00 : 0x0000;

    frame.append(static_cast<char>(slaveAddress));
    frame.append(static_cast<char>(ModbusFunctionCode::WriteSingleCoil));
    frame.append(static_cast<char>((address >> 8) & 0xFF));
    frame.append(static_cast<char>(address & 0xFF));
    frame.append(static_cast<char>((valueToSend >> 8) & 0xFF));
    frame.append(static_cast<char>(valueToSend & 0xFF));
    return appendCRC(frame);
}

QByteArray ModbusRTUProtocol::buildWriteSingleRegisterRequest(quint8 slaveAddress, quint16 address, quint16 value)
{
    QByteArray frame;
    frame.append(static_cast<char>(slaveAddress));
    frame.append(static_cast<char>(ModbusFunctionCode::WriteSingleRegister));
    frame.append(static_cast<char>((address >> 8) & 0xFF));
    frame.append(static_cast<char>(address & 0xFF));
    frame.append(static_cast<char>((value >> 8) & 0xFF));
    frame.append(static_cast<char>(value & 0xFF));
    return appendCRC(frame);
}

QByteArray ModbusRTUProtocol::buildWriteMultipleCoilsRequest(quint8 slaveAddress, quint16 startAddress, const QList<bool>& values)
{
    QByteArray frame;
    quint16 quantity = values.size();
    quint8 byteCount = (quantity + 7) / 8;

    frame.append(static_cast<char>(slaveAddress));
    frame.append(static_cast<char>(ModbusFunctionCode::WriteMultipleCoils));
    frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(startAddress & 0xFF));
    frame.append(static_cast<char>((quantity >> 8) & 0xFF));
    frame.append(static_cast<char>(quantity & 0xFF));
    frame.append(static_cast<char>(byteCount));

    quint8 byteValue = 0;
    for (int i = 0; i < quantity; ++i)
    {
        if (values[i])
        {
            byteValue |= (1 << (i % 8));
        }
        if ((i % 8) == 7 || i == quantity - 1)
        {
            frame.append(static_cast<char>(byteValue));
            byteValue = 0;
        }
    }

    return appendCRC(frame);
}

QByteArray ModbusRTUProtocol::buildWriteMultipleRegistersRequest(quint8 slaveAddress, quint16 startAddress, const QList<quint16>& values)
{
    QByteArray frame;
    quint16 quantity = values.size();
    quint8 byteCount = quantity * 2;

    frame.append(static_cast<char>(slaveAddress));
    frame.append(static_cast<char>(ModbusFunctionCode::WriteMultipleRegisters));
    frame.append(static_cast<char>((startAddress >> 8) & 0xFF));
    frame.append(static_cast<char>(startAddress & 0xFF));
    frame.append(static_cast<char>((quantity >> 8) & 0xFF));
    frame.append(static_cast<char>(quantity & 0xFF));
    frame.append(static_cast<char>(byteCount));

    for (quint16 value : values)
    {
        frame.append(static_cast<char>((value >> 8) & 0xFF));
        frame.append(static_cast<char>(value & 0xFF));
    }

    return appendCRC(frame);
}

ModbusRTUFrame ModbusRTUProtocol::parseResponse(const QByteArray& data, bool& success, QString& errorMsg) const
{
    ModbusRTUFrame frame;
    success = false;

    if (data.size() < 4)
    {
        errorMsg = "Frame too short";
        return frame;
    }

    if (!verifyCRC(data))
    {
        errorMsg = "CRC validation failed";
        return frame;
    }

    frame.slaveAddress = static_cast<quint8>(data[0]);
    frame.functionCode = static_cast<quint8>(data[1]);

    if (frame.functionCode & 0x80)
    {
        quint8 errorCode = static_cast<quint8>(data[2]);
        errorMsg = errorCodeToString(static_cast<ModbusErrorCode>(errorCode));
        return frame;
    }

    frame.data = data.mid(2, data.size() - 4);
    frame.crc = (static_cast<quint8>(data[data.size() - 1]) << 8) |
                static_cast<quint8>(data[data.size() - 2]);

    success = true;
    return frame;
}

QString ModbusRTUProtocol::errorCodeToString(ModbusErrorCode errorCode) const
{
    switch (errorCode)
    {
        case ModbusErrorCode::NoError:
            return "No Error";
        case ModbusErrorCode::IllegalFunction:
            return "Illegal Function";
        case ModbusErrorCode::IllegalDataAddress:
            return "Illegal Data Address";
        case ModbusErrorCode::IllegalDataValue:
            return "Illegal Data Value";
        case ModbusErrorCode::SlaveDeviceFailure:
            return "Slave Device Failure";
        case ModbusErrorCode::Acknowledge:
            return "Acknowledge";
        case ModbusErrorCode::SlaveDeviceBusy:
            return "Slave Device Busy";
        case ModbusErrorCode::MemoryParityError:
            return "Memory Parity Error";
        case ModbusErrorCode::GatewayPathUnavailable:
            return "Gateway Path Unavailable";
        case ModbusErrorCode::GatewayTargetDeviceFailedToRespond:
            return "Gateway Target Device Failed to Respond";
        default:
            return "Unknown Error";
    }
}

QVariantMap ModbusRTUProtocol::parseReadCoilsResponse(const QByteArray& data) const
{
    QVariantMap result;
    result["error"] = false;

    if (data.size() < 4)
    {
        result["error"] = true;
        result["errorMessage"] = "Invalid response length";
        return result;
    }

    quint8 byteCount = static_cast<quint8>(data[2]);
    QByteArray coilData = data.mid(3, byteCount);

    QList<bool> coils;
    for (int i = 0; i < byteCount; ++i)
    {
        for (int j = 0; j < 8; ++j)
        {
            coils.append((coilData[i] >> j) & 0x01);
        }
    }

    result["byteCount"] = byteCount;
    result["coils"] = QVariant::fromValue(coils);
    return result;
}

QVariantMap ModbusRTUProtocol::parseReadRegistersResponse(const QByteArray& data) const
{
    QVariantMap result;
    result["error"] = false;

    if (data.size() < 4)
    {
        result["error"] = true;
        result["errorMessage"] = "Invalid response length";
        return result;
    }

    quint8 byteCount = static_cast<quint8>(data[2]);
    QByteArray registerData = data.mid(3, byteCount);

    QList<quint16> registers;
    for (int i = 0; i < byteCount; i += 2)
    {
        quint16 value = (static_cast<quint8>(registerData[i]) << 8) |
                        static_cast<quint8>(registerData[i + 1]);
        registers.append(value);
    }

    result["byteCount"] = byteCount;
    result["registers"] = QVariant::fromValue(registers);
    return result;
}

QVariantMap ModbusRTUProtocol::parseWriteSingleCoilResponse(const QByteArray& data) const
{
    QVariantMap result;
    result["error"] = false;

    if (data.size() != 8)
    {
        result["error"] = true;
        result["errorMessage"] = "Invalid response length";
        return result;
    }

    quint16 address = (static_cast<quint8>(data[2]) << 8) | static_cast<quint8>(data[3]);
    quint16 value = (static_cast<quint8>(data[4]) << 8) | static_cast<quint8>(data[5]);

    result["address"] = address;
    result["value"] = (value == 0xFF00);
    return result;
}

QVariantMap ModbusRTUProtocol::parseWriteSingleRegisterResponse(const QByteArray& data) const
{
    QVariantMap result;
    result["error"] = false;

    if (data.size() != 8)
    {
        result["error"] = true;
        result["errorMessage"] = "Invalid response length";
        return result;
    }

    quint16 address = (static_cast<quint8>(data[2]) << 8) | static_cast<quint8>(data[3]);
    quint16 value = (static_cast<quint8>(data[4]) << 8) | static_cast<quint8>(data[5]);

    result["address"] = address;
    result["value"] = value;
    return result;
}

QVariantMap ModbusRTUProtocol::parseWriteMultipleCoilsResponse(const QByteArray& data) const
{
    QVariantMap result;
    result["error"] = false;

    if (data.size() != 8)
    {
        result["error"] = true;
        result["errorMessage"] = "Invalid response length";
        return result;
    }

    quint16 startAddress = (static_cast<quint8>(data[2]) << 8) | static_cast<quint8>(data[3]);
    quint16 quantity = (static_cast<quint8>(data[4]) << 8) | static_cast<quint8>(data[5]);

    result["startAddress"] = startAddress;
    result["quantity"] = quantity;
    return result;
}

QVariantMap ModbusRTUProtocol::parseWriteMultipleRegistersResponse(const QByteArray& data) const
{
    QVariantMap result;
    result["error"] = false;

    if (data.size() != 8)
    {
        result["error"] = true;
        result["errorMessage"] = "Invalid response length";
        return result;
    }

    quint16 startAddress = (static_cast<quint8>(data[2]) << 8) | static_cast<quint8>(data[3]);
    quint16 quantity = (static_cast<quint8>(data[4]) << 8) | static_cast<quint8>(data[5]);

    result["startAddress"] = startAddress;
    result["quantity"] = quantity;
    return result;
}
