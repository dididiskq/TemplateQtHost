#include <QTest>
#include <QObject>
#include "../src/protocol/ModbusRTU/ModbusRTUProtocol.h"

class TestModbusRTUProtocol : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void cleanupTestCase();
    
    void testCRC16Calculation();
    void testBuildReadCoilsRequest();
    void testBuildReadHoldingRegistersRequest();
    void testBuildWriteSingleRegisterRequest();
    void testBuildWriteSingleCoilRequest();
    void testEncodeReadRequest();
    void testDecodeReadCoilsResponse();
    void testDecodeReadRegistersResponse();
    void testDecodeErrorResponse();
    void testValidateFrame();

private:
    ModbusRTUProtocol* m_protocol;
};

void TestModbusRTUProtocol::initTestCase()
{
    m_protocol = new ModbusRTUProtocol();
}

void TestModbusRTUProtocol::cleanupTestCase()
{
    delete m_protocol;
}

void TestModbusRTUProtocol::testCRC16Calculation()
{
    QByteArray testData = "\x01\x03\x00\x00\x00\x01";
    quint16 crc = m_protocol->calculateCRC16(testData);
    
    QCOMPARE(crc, static_cast<quint16>(0x840A));
    
    QByteArray testData2 = "\x01\x03\x04\x00\x64\x00\x01";
    quint16 crc2 = m_protocol->calculateCRC16(testData2);
    QCOMPARE(crc2, static_cast<quint16>(0xB5CD));
}

void TestModbusRTUProtocol::testBuildReadCoilsRequest()
{
    QByteArray frame = m_protocol->buildReadCoilsRequest(0x01, 0x0000, 0x0010);
    
    QCOMPARE(frame.size(), 8);
    QCOMPARE(static_cast<quint8>(frame[0]), static_cast<quint8>(0x01));
    QCOMPARE(static_cast<quint8>(frame[1]), static_cast<quint8>(0x01));
    QCOMPARE(static_cast<quint8>(frame[2]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[3]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[4]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[5]), static_cast<quint8>(0x10));
}

void TestModbusRTUProtocol::testBuildReadHoldingRegistersRequest()
{
    QByteArray frame = m_protocol->buildReadHoldingRegistersRequest(0x01, 0x0000, 0x0001);
    
    QCOMPARE(frame.size(), 8);
    QCOMPARE(static_cast<quint8>(frame[0]), static_cast<quint8>(0x01));
    QCOMPARE(static_cast<quint8>(frame[1]), static_cast<quint8>(0x03));
    QCOMPARE(static_cast<quint8>(frame[2]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[3]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[4]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[5]), static_cast<quint8>(0x01));
}

void TestModbusRTUProtocol::testBuildWriteSingleRegisterRequest()
{
    QByteArray frame = m_protocol->buildWriteSingleRegisterRequest(0x01, 0x0001, 0x0064);
    
    QCOMPARE(frame.size(), 8);
    QCOMPARE(static_cast<quint8>(frame[0]), static_cast<quint8>(0x01));
    QCOMPARE(static_cast<quint8>(frame[1]), static_cast<quint8>(0x06));
    QCOMPARE(static_cast<quint8>(frame[2]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[3]), static_cast<quint8>(0x01));
    QCOMPARE(static_cast<quint8>(frame[4]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[5]), static_cast<quint8>(0x64));
}

void TestModbusRTUProtocol::testBuildWriteSingleCoilRequest()
{
    QByteArray frame = m_protocol->buildWriteSingleCoilRequest(0x01, 0x0000, true);
    
    QCOMPARE(frame.size(), 8);
    QCOMPARE(static_cast<quint8>(frame[0]), static_cast<quint8>(0x01));
    QCOMPARE(static_cast<quint8>(frame[1]), static_cast<quint8>(0x05));
    QCOMPARE(static_cast<quint8>(frame[2]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[3]), static_cast<quint8>(0x00));
    QCOMPARE(static_cast<quint8>(frame[4]), static_cast<quint8>(0xFF));
    QCOMPARE(static_cast<quint8>(frame[5]), static_cast<quint8>(0x00));
}

void TestModbusRTUProtocol::testEncodeReadRequest()
{
    QVariantMap params;
    params["functionCode"] = 0x03;
    params["slaveAddress"] = 0x01;
    params["startAddress"] = 0x0000;
    params["quantity"] = 0x0001;
    
    QByteArray frame = m_protocol->encode(params);
    
    QCOMPARE(frame.size(), 8);
    QCOMPARE(static_cast<quint8>(frame[0]), static_cast<quint8>(0x01));
    QCOMPARE(static_cast<quint8>(frame[1]), static_cast<quint8>(0x03));
}

void TestModbusRTUProtocol::testDecodeReadCoilsResponse()
{
    QByteArray response = "\x01\x01\x02\x05\x00\x00\x00";
    response.append(static_cast<char>(0xF1));
    response.append(static_cast<char>(0xF8));
    
    QVariantMap result = m_protocol->decode(response);
    
    QCOMPARE(result["error"].toBool(), false);
    QVERIFY(result.contains("coils"));
}

void TestModbusRTUProtocol::testDecodeReadRegistersResponse()
{
    QByteArray response = "\x01\x03\x02\x00\x64\x00\x00";
    response.append(static_cast<char>(0xB9));
    response.append(static_cast<char>(0x88));
    
    QVariantMap result = m_protocol->decode(response);
    
    QCOMPARE(result["error"].toBool(), false);
    QVERIFY(result.contains("registers"));
    QVector<quint16> registers = result["registers"].value<QVector<quint16>>();
    QCOMPARE(registers.size(), 1);
    QCOMPARE(registers[0], static_cast<quint16>(100));
}

void TestModbusRTUProtocol::testDecodeErrorResponse()
{
    QByteArray errorResponse = "\x01\x83\x02\x00\x00";
    errorResponse.append(static_cast<char>(0xC1));
    errorResponse.append(static_cast<char>(0xF8));
    
    QVariantMap result = m_protocol->decode(errorResponse);
    
    QCOMPARE(result["error"].toBool(), true);
    QCOMPARE(result["errorCode"].toInt(), 2);
}

void TestModbusRTUProtocol::testValidateFrame()
{
    QByteArray validFrame = "\x01\x03\x00\x00\x00\x01";
    validFrame.append(static_cast<char>(0x84));
    validFrame.append(static_cast<char>(0x0A));
    
    QCOMPARE(m_protocol->validate(validFrame), true);
    
    QByteArray invalidFrame = "\x01\x03\x00\x00\x00\x01";
    invalidFrame.append(static_cast<char>(0x00));
    invalidFrame.append(static_cast<char>(0x00));
    
    QCOMPARE(m_protocol->validate(invalidFrame), false);
}

QTEST_APPLESS_MAIN(TestModbusRTUProtocol)
#include "test_modbus_protocol.moc"
