#pragma once

#include <QObject>
#include <QByteArray>
#include <QVector>
#include <functional>

/**
 * @brief 协议帧解析器基类
 * 
 * 使用方式：
 * 1. 继承此类实现具体协议的解析逻辑
 * 2. 实现 frameLength() 返回完整帧的长度
 * 3. 实现 validateFrame() 验证帧的合法性
 * 4. 在 SerialCommunication 中注册使用
 */
class ProtocolFrameParser : public QObject
{
    Q_OBJECT

public:
    explicit ProtocolFrameParser(QObject* parent = nullptr);
    virtual ~ProtocolFrameParser();

    /**
     * @brief 获取完整帧的长度
     * @param data 当前接收到的数据（从帧头开始）
     * @return 完整帧的长度，如果数据不足则返回 0 或负数
     * 
     * 示例（Modbus RTU）：
     * - 固定长度协议：返回固定值（如 8）
     * - 可变长度协议：从数据中解析长度字段
     */
    virtual int frameLength(const QByteArray& data) = 0;

    /**
     * @brief 验证帧的合法性
     * @param frame 完整的帧数据
     * @return true 帧合法，false 帧非法
     * 
     * 示例：
     * - CRC 校验
     * - 和校验
     * - 格式验证
     */
    virtual bool validateFrame(const QByteArray& frame) = 0;

    /**
     * @brief 查找帧头位置
     * @param data 接收到的原始数据
     * @return 帧头位置，如果未找到返回 -1
     * 
     * 示例：
     * - 固定帧头：查找特定字节（如 0xAA）
     * - 多字节帧头：查找字节序列（如 0xAA 0x55）
     */
    virtual int findFrameHeader(const QByteArray& data);

    /**
     * @brief 解析一帧数据
     * @param frame 完整的帧数据
     * @return 解析后的数据（去掉帧头、校验等）
     */
    virtual QByteArray parseFrame(const QByteArray& frame);

    /**
     * @brief 获取协议名称
     */
    virtual QString protocolName() const = 0;
};

/**
 * @brief Modbus RTU 协议解析器示例
 */
class ModbusRTUParser : public ProtocolFrameParser
{
    Q_OBJECT

public:
    explicit ModbusRTUParser(QObject* parent = nullptr);
    
    int frameLength(const QByteArray& data) override;
    bool validateFrame(const QByteArray& frame) override;
    int findFrameHeader(const QByteArray& data) override;
    QString protocolName() const override { return "Modbus RTU"; }

private:
    quint16 calculateCRC16(const QByteArray& data) const;
};

/**
 * @brief 固定帧头 + 长度字段协议解析器
 * 
 * 帧格式：[帧头 2 字节][长度 1 字节][数据 N 字节][校验 1 字节]
 * 示例：AA 55 05 XX XX XX XX CS
 */
class FixedHeaderLengthParser : public ProtocolFrameParser
{
    Q_OBJECT

public:
    explicit FixedHeaderLengthParser(
        const QByteArray& frameHeader,  // 帧头（如 0xAA 0x55）
        int lengthFieldOffset = 2,       // 长度字段偏移
        int lengthFieldSize = 1,         // 长度字段大小
        int headerSize = 0,              // 帧头大小（0 表示使用 frameHeader.size()）
        int checksumSize = 1,            // 校验和大小（0 表示无校验）
        QObject* parent = nullptr
    );

    int frameLength(const QByteArray& data) override;
    bool validateFrame(const QByteArray& frame) override;
    int findFrameHeader(const QByteArray& data) override;
    QString protocolName() const override { return m_protocolName; }

private:
    QByteArray m_frameHeader;
    int m_lengthFieldOffset;
    int m_lengthFieldSize;
    int m_headerSize;
    int m_checksumSize;
    QString m_protocolName;
};
