#include "HCIUProtocolFrameParser.h"
#include <QtDebug>

HCIUProtocolFrameParser::HCIUProtocolFrameParser(QObject* parent)
    : ProtocolFrameParser(parent)
{
}

HCIUProtocolFrameParser::~HCIUProtocolFrameParser()
{
}

int HCIUProtocolFrameParser::frameLength(const QByteArray& data)
{
    // 至少需要包含帧头 (STX+INF+SEQ+DLEN)
    if (data.size() < HEADER_SIZE)
    {
        return 0;
    }

    // 检查 STX 是否正确
    if (static_cast<quint8>(data[0]) != STX_VALUE)
    {
        return -1;  // 无效的帧头
    }

    // 从 DLEN 字段（索引 3）读取数据长度
    quint8 dlen = static_cast<quint8>(data[3]);

    // 完整帧长度 = STX(1) + INF(1) + SEQ(1) + DLEN(1) + DATA(dlen) + BCC(1)
    return MIN_FRAME_LENGTH + dlen;
}

bool HCIUProtocolFrameParser::validateFrame(const QByteArray& frame)
{
    // 检查最小长度
    if (frame.size() < MIN_FRAME_LENGTH)
    {
        return false;
    }

    // 1. 验证 STX
    if (static_cast<quint8>(frame[0]) != STX_VALUE)
    {
        qWarning() << "HCIU Protocol: Invalid STX" << QString::number(static_cast<quint8>(frame[0]), 16);
        return false;
    }

    // 2. 验证 BCC 校验
    quint8 inf = getINF(frame);
    quint8 seq = getSEQ(frame);
    quint8 dlen = getDLEN(frame);
    QByteArray data = getDATA(frame);
    quint8 receivedBCC = getBCC(frame);

    quint8 calculatedBCC = calculateBCC(inf, seq, dlen, data);

    if (receivedBCC != calculatedBCC)
    {
        qWarning() << "HCIU Protocol: BCC check failed"
                   << "Received:" << QString::number(receivedBCC, 16)
                   << "Calculated:" << QString::number(calculatedBCC, 16);
        return false;
    }

    return true;
}

int HCIUProtocolFrameParser::findFrameHeader(const QByteArray& data)
{
    // 查找 STX (0x02)
    for (int i = 0; i < data.size(); ++i)
    {
        if (static_cast<quint8>(data[i]) == STX_VALUE)
        {
            return i;
        }
    }
    return -1;
}

QByteArray HCIUProtocolFrameParser::parseFrame(const QByteArray& frame)
{
    if (!validateFrame(frame))
    {
        return QByteArray();
    }

    // 返回去掉 STX 和 BCC 的有效数据部分
    // 即：INF + SEQ + DLEN + DATA
    return frame.mid(1, frame.size() - 2);
}

quint8 HCIUProtocolFrameParser::getINF(const QByteArray& frame) const
{
    if (frame.size() < 2)
    {
        return 0;
    }
    return static_cast<quint8>(frame[1]);
}

quint8 HCIUProtocolFrameParser::getSEQ(const QByteArray& frame) const
{
    if (frame.size() < 3)
    {
        return 0;
    }
    return static_cast<quint8>(frame[2]);
}

quint8 HCIUProtocolFrameParser::getDLEN(const QByteArray& frame) const
{
    if (frame.size() < 4)
    {
        return 0;
    }
    return static_cast<quint8>(frame[3]);
}

QByteArray HCIUProtocolFrameParser::getDATA(const QByteArray& frame) const
{
    if (frame.size() <= MIN_FRAME_LENGTH)
    {
        return QByteArray();
    }

    quint8 dlen = getDLEN(frame);
    if (dlen == 0)
    {
        return QByteArray();
    }

    // DATA 从索引 4 开始，长度为 DLEN
    return frame.mid(4, dlen);
}

quint8 HCIUProtocolFrameParser::getBCC(const QByteArray& frame) const
{
    if (frame.isEmpty())
    {
        return 0;
    }
    return static_cast<quint8>(frame.back());
}

QByteArray HCIUProtocolFrameParser::buildFrame(quint8 inf, quint8 seq, const QByteArray& data)
{
    QByteArray frame;

    // 1. STX
    frame.append(static_cast<char>(STX_VALUE));

    // 2. INF
    frame.append(static_cast<char>(inf));

    // 3. SEQ
    frame.append(static_cast<char>(seq));

    // 4. DLEN
    quint8 dlen = static_cast<quint8>(data.size() & 0xFF);
    frame.append(static_cast<char>(dlen));

    // 5. DATA
    frame.append(data);

    // 6. BCC
    quint8 bcc = calculateBCC(inf, seq, dlen, data);
    frame.append(static_cast<char>(bcc));

    return frame;
}

quint8 HCIUProtocolFrameParser::calculateBCC(quint8 inf, quint8 seq, quint8 dlen, const QByteArray& data)
{
    quint8 bcc = 0;

    // BCC = INF ^ SEQ ^ DLEN ^ DATA[0] ^ DATA[1] ^ ... ^ DATA[N-1]
    bcc ^= inf;
    bcc ^= seq;
    bcc ^= dlen;

    for (int i = 0; i < data.size(); ++i)
    {
        bcc ^= static_cast<quint8>(data[i]);
    }

    return bcc;
}
