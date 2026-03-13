#pragma once

#include "../communication/ProtocolFrameParser.h"

/**
 * @brief HCI-U 协议帧解析器
 * 
 * 协议格式：
 * [STX 1 字节][INF 1 字节][SEQ 1 字节][DLEN 1 字节][DATA N 字节][BCC 1 字节]
 * 
 * - STX (Start TeXt): 报头，固定为 0x02
 * - INF (INFormation): 命令/应答/消息类型
 * - SEQ (SEQuence): 序列号，用于匹配请求和响应
 * - DLEN (Data LENgth): 数据长度，表示 DATA 字段的字节数
 * - DATA: 实际数据内容
 * - BCC (Block Check Character): 校验字节
 *   算法：BCC = INF ^ SEQ ^ DLEN ^ DATA[0] ^ DATA[1] ^ ... ^ DATA[N-1]
 *   （所有字节的异或和）
 * 
 * 完整帧长度 = 1(STX) + 1(INF) + 1(SEQ) + 1(DLEN) + N(DATA) + 1(BCC) = 5 + N
 */
class HCIUProtocolFrameParser : public ProtocolFrameParser
{
    Q_OBJECT

public:
    explicit HCIUProtocolFrameParser(QObject* parent = nullptr);
    ~HCIUProtocolFrameParser() override;

    /**
     * @brief 获取完整帧的长度
     * @param data 当前接收到的数据
     * @return 完整帧的长度，如果数据不足返回 0
     * 
     * 最小帧长度：STX(1) + INF(1) + SEQ(1) + DLEN(1) + BCC(1) = 5 字节
     * 完整帧长度：5 + DLEN
     */
    int frameLength(const QByteArray& data) override;

    /**
     * @brief 验证帧的合法性
     * @param frame 完整的帧数据
     * @return true 帧合法，false 帧非法
     * 
     * 验证内容：
     * 1. STX 是否为 0x02
     * 2. BCC 校验是否正确
     */
    bool validateFrame(const QByteArray& frame) override;

    /**
     * @brief 查找帧头位置
     * @param data 接收到的原始数据
     * @return 帧头位置，如果未找到返回 -1
     * 
     * 查找第一个 STX(0x02) 字节的位置
     */
    int findFrameHeader(const QByteArray& data) override;

    /**
     * @brief 解析帧数据
     * @param frame 完整的帧数据
     * @return 解析后的数据（包含协议字段信息）
     */
    QByteArray parseFrame(const QByteArray& frame) override;

    QString protocolName() const override { return "HCI-U Protocol"; }

    // 协议字段访问方法
    quint8 getSTX() const { return 0x02; }
    quint8 getINF(const QByteArray& frame) const;
    quint8 getSEQ(const QByteArray& frame) const;
    quint8 getDLEN(const QByteArray& frame) const;
    QByteArray getDATA(const QByteArray& frame) const;
    quint8 getBCC(const QByteArray& frame) const;

    // 构建帧的方法
    static QByteArray buildFrame(quint8 inf, quint8 seq, const QByteArray& data);
    static quint8 calculateBCC(quint8 inf, quint8 seq, quint8 dlen, const QByteArray& data);

    // 常量定义
    static constexpr quint8 STX_VALUE = 0x02;  // 帧头固定值
    static constexpr int HEADER_SIZE = 4;      // 帧头大小 (STX+INF+SEQ+DLEN)
    static constexpr int BCC_SIZE = 1;         // BCC 大小
    static constexpr int MIN_FRAME_LENGTH = 5; // 最小帧长度
};

/**
 * @brief HCI-U 协议 INF 字段定义
 * 
 * INF 字节格式：[7:4] 保留 [3:0] 功能码
 * 或根据具体协议定义
 */
namespace HCIUCommand
{
    // 命令类型示例（根据实际协议修改）
    constexpr quint8 CMD_READ = 0x01;      // 读命令
    constexpr quint8 CMD_WRITE = 0x02;     // 写命令
    constexpr quint8 CMD_QUERY = 0x03;     // 查询命令
    constexpr quint8 CMD_CONTROL = 0x04;   // 控制命令
    
    // 响应类型
    constexpr quint8 RSP_ACK = 0x80;       // 确认响应
    constexpr quint8 RSP_NACK = 0x81;      // 否定响应
    
    // 消息类型
    constexpr quint8 MSG_NOTIFY = 0xC0;    // 通知消息
    constexpr quint8 MSG_REPORT = 0xC1;    // 报告消息
}
