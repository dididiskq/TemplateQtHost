#include "ProtocolFrameParser.h"
#include <QtDebug>

// ============================================================================
// ProtocolFrameParser
// ============================================================================

ProtocolFrameParser::ProtocolFrameParser(QObject* parent)
    : QObject(parent)
{
}

ProtocolFrameParser::~ProtocolFrameParser()
{
}

int ProtocolFrameParser::findFrameHeader(const QByteArray& data)
{
    // 默认实现：假设第一个字节就是帧头
    return data.isEmpty() ? -1 : 0;
}

QByteArray ProtocolFrameParser::parseFrame(const QByteArray& frame)
{
    // 默认返回整个帧
    return frame;
}

// ============================================================================
// ModbusRTUParser
// ============================================================================

ModbusRTUParser::ModbusRTUParser(QObject* parent)
    : ProtocolFrameParser(parent)
{
}

int ModbusRTUParser::frameLength(const QByteArray& data)
{
    // Modbus RTU 最小帧长度：从站地址 (1) + 功能码 (1) + 数据 (0+) + CRC(2) = 4
    if (data.size() < 4) {
        return 0;
    }

    // 根据功能码确定帧长度
    quint8 functionCode = static_cast<quint8>(data[1]);
    
    // 主站请求帧（读/写操作）
    if (data.size() >= 6) {
        // 读操作：地址 (1) + 功能码 (1) + 起始地址 (2) + 数量 (2) + CRC(2) = 8
        if (functionCode == 0x03 || functionCode == 0x04 ||
            functionCode == 0x01 || functionCode == 0x02) {
            return 8;
        }
        // 写单个寄存器/线圈：地址 (1) + 功能码 (1) + 地址 (2) + 值 (2) + CRC(2) = 8
        if (functionCode == 0x05 || functionCode == 0x06) {
            return 8;
        }
    }

    // 从站响应帧
    if (functionCode & 0x80) {
        // 错误响应：地址 (1) + 功能码 (1) + 错误码 (1) + CRC(2) = 5
        return 5;
    }

    // 根据功能码计算响应帧长度
    switch (functionCode) {
        case 0x03:  // 读保持寄存器
        case 0x04:  // 读输入寄存器
        case 0x01:  // 读线圈
        case 0x02:  // 读离散量
            if (data.size() >= 3) {
                quint8 byteCount = static_cast<quint8>(data[2]);
                return 3 + byteCount + 2;  // 地址 + 功能码 + 字节数 + 数据 + CRC
            }
            break;
            
        case 0x05:  // 写单个线圈
        case 0x06:  // 写单个寄存器
            return 8;
            
        case 0x0F:  // 写多个线圈
        case 0x10:  // 写多个寄存器
            if (data.size() >= 6) {
                return 8;  // 地址 + 功能码 + 起始地址 + 数量 + CRC
            }
            break;
    }

    return 0;  // 无法确定长度
}

bool ModbusRTUParser::validateFrame(const QByteArray& frame)
{
    if (frame.size() < 4) {
        return false;
    }

    // 验证 CRC16
    quint16 receivedCrc = (static_cast<quint8>(frame[frame.size() - 1]) << 8) |
                          static_cast<quint8>(frame[frame.size() - 2]);
    
    QByteArray dataWithoutCrc = frame.left(frame.size() - 2);
    quint16 calculatedCrc = calculateCRC16(dataWithoutCrc);
    
    return receivedCrc == calculatedCrc;
}

int ModbusRTUParser::findFrameHeader(const QByteArray& data)
{
    // Modbus RTU 没有固定帧头，第一个字节就是从站地址
    // 地址范围：1-247 (0x01-0xF7)
    for (int i = 0; i < data.size(); ++i) {
        quint8 addr = static_cast<quint8>(data[i]);
        if (addr >= 0x01 && addr <= 0xF7) {
            return i;
        }
    }
    return -1;
}

quint16 ModbusRTUParser::calculateCRC16(const QByteArray& data) const
{
    quint16 crc = 0xFFFF;
    
    for (int i = 0; i < data.size(); ++i) {
        crc ^= static_cast<quint8>(data[i]);
        for (int j = 0; j < 8; ++j) {
            if (crc & 0x0001) {
                crc >>= 1;
                crc ^= 0xA001;
            } else {
                crc >>= 1;
            }
        }
    }
    
    return crc;
}

// ============================================================================
// FixedHeaderLengthParser
// ============================================================================

FixedHeaderLengthParser::FixedHeaderLengthParser(
    const QByteArray& frameHeader,
    int lengthFieldOffset,
    int lengthFieldSize,
    int headerSize,
    int checksumSize,
    QObject* parent
)
    : ProtocolFrameParser(parent)
    , m_frameHeader(frameHeader)
    , m_lengthFieldOffset(lengthFieldOffset)
    , m_lengthFieldSize(lengthFieldSize)
    , m_headerSize(headerSize > 0 ? headerSize : frameHeader.size())
    , m_checksumSize(checksumSize)
    , m_protocolName(QString("FixedHeader[%1]").arg(frameHeader.toHex()))
{
}

int FixedHeaderLengthParser::frameLength(const QByteArray& data)
{
    // 数据至少要包含帧头和长度字段
    int minLength = m_headerSize + m_lengthFieldSize;
    if (data.size() < minLength) {
        return 0;
    }

    // 解析长度字段
    int dataLength = 0;
    for (int i = 0; i < m_lengthFieldSize; ++i) {
        int offset = m_lengthFieldOffset + i;
        if (offset < data.size()) {
            dataLength |= (static_cast<quint8>(data[offset]) << (i * 8));
        }
    }

    // 完整帧长度 = 帧头 + 长度字段 + 数据 + 校验
    return m_headerSize + m_lengthFieldSize + dataLength + m_checksumSize;
}

bool FixedHeaderLengthParser::validateFrame(const QByteArray& frame)
{
    // 验证帧头
    if (frame.size() < m_headerSize) {
        return false;
    }

    for (int i = 0; i < m_frameHeader.size(); ++i) {
        if (static_cast<quint8>(frame[i]) != static_cast<quint8>(m_frameHeader[i])) {
            return false;
        }
    }

    // 如果有校验，验证校验和
    if (m_checksumSize > 0) {
        // 简单校验和验证（可以根据需要扩展）
        quint8 checksum = 0;
        for (int i = 0; i < frame.size() - m_checksumSize; ++i) {
            checksum += static_cast<quint8>(frame[i]);
        }
        
        // 比较校验和（假设校验和在帧尾）
        for (int i = 0; i < m_checksumSize; ++i) {
            int offset = frame.size() - m_checksumSize + i;
            if (offset >= 0 && offset < frame.size()) {
                if (static_cast<quint8>(frame[offset]) != ((checksum >> (i * 8)) & 0xFF)) {
                    return false;
                }
            }
        }
    }

    return true;
}

int FixedHeaderLengthParser::findFrameHeader(const QByteArray& data)
{
    if (m_frameHeader.isEmpty() || data.isEmpty()) {
        return -1;
    }

    // 查找帧头
    for (int i = 0; i <= data.size() - m_frameHeader.size(); ++i) {
        bool found = true;
        for (int j = 0; j < m_frameHeader.size(); ++j) {
            if (static_cast<quint8>(data[i + j]) != static_cast<quint8>(m_frameHeader[j])) {
                found = false;
                break;
            }
        }
        if (found) {
            return i;
        }
    }

    return -1;
}
