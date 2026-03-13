# HCI-U 协议帧解析器使用说明

## 协议格式

```
┌─────┬─────┬─────┬──────┬──────┬─────┐
│ STX │ INF │ SEQ │ DLEN │ DATA │ BCC │
├──────────┼───────────┼───────────┤
│1 字节│1 字节│1 字节│1 字节 │N 字节 │1 字节│
└─────┴─────┴─────┴──────┴──────┴─────┘
```

### 字段说明

| 字段 | 名称 | 长度 | 说明 |
|------|------|------|------|
| **STX** | 报头 | 1 字节 | 固定为 `0x02` |
| **INF** | 命令/应答 | 1 字节 | 命令类型、响应类型或消息类型 |
| **SEQ** | 序列号 | 1 字节 | 用于匹配请求和响应（0x00-0xFF） |
| **DLEN** | 数据长度 | 1 字节 | DATA 字段的字节数（0-255） |
| **DATA** | 数据 | N 字节 | 实际数据内容（可以为空） |
| **BCC** | 校验 | 1 字节 | 异或校验：`BCC = INF ^ SEQ ^ DLEN ^ DATA` |

### BCC 校验算法

```cpp
BCC = INF ^ SEQ ^ DLEN ^ DATA[0] ^ DATA[1] ^ ... ^ DATA[N-1]
```

即：从 INF 开始到 DATA 结束，所有字节的异或和。

## 使用方法

### 1. 基本使用

```cpp
#include "HCIUProtocolFrameParser.h"

// 创建解析器
auto parser = QSharedPointer<HCIUProtocolFrameParser>::create();

// 设置到串口通信类
serialComm->setFrameParser(parser);
serialComm->setProtocolBasedParsing(true);

// 连接信号
connect(serialComm, &SerialCommunication::frameReceived,
        [](const QByteArray& frame) {
    qDebug() << "收到 HCI-U 帧:" << frame.toHex();
    
    // 解析字段
    HCIUProtocolFrameParser hciParser;
    quint8 inf = hciParser.getINF(frame);
    quint8 seq = hciParser.getSEQ(frame);
    quint8 dlen = hciParser.getDLEN(frame);
    QByteArray data = hciParser.getDATA(frame);
    quint8 bcc = hciParser.getBCC(frame);
    
    qDebug() << "INF:" << QString::number(inf, 16);
    qDebug() << "SEQ:" << QString::number(seq, 16);
    qDebug() << "DATA:" << data.toHex();
});
```

### 2. 构建发送帧

```cpp
#include "HCIUProtocolFrameParser.h"

// 示例 1：发送读命令
quint8 inf = HCIUCommand::CMD_READ;  // 0x01
quint8 seq = 0x01;                    // 序列号
QByteArray data;
data.append(static_cast<char>(0x00)); // 寄存器地址高字节
data.append(static_cast<char>(0x01)); // 寄存器地址低字节

QByteArray frame = HCIUProtocolFrameParser::buildFrame(inf, seq, data);
// frame: 02 01 01 02 00 01 BCC

serialComm->send(frame);
```

```cpp
// 示例 2：发送写命令
quint8 inf = HCIUCommand::CMD_WRITE;  // 0x02
quint8 seq = 0x02;
QByteArray data;
data.append(static_cast<char>(0x00)); // 地址
data.append(static_cast<char>(0x01));
data.append(static_cast<char>(0x12)); // 值高字节
data.append(static_cast<char>(0x34)); // 值低字节

QByteArray frame = HCIUProtocolFrameParser::buildFrame(inf, seq, data);
serialComm->send(frame);
```

### 3. 在 SerialTool 中使用

修改 `SerialTool::initialize()` 或 `setupConnections()`：

```cpp
#include "../../src/protocol/HCIU/HCIUProtocolFrameParser.h"

void SerialTool::initialize()
{
    // ... 其他初始化代码 ...
    
    // 创建 HCI-U 协议解析器
    auto hciuParser = QSharedPointer<HCIUProtocolFrameParser>::create();
    m_serialComm->setFrameParser(hciuParser);
    
    // 启用基于协议的分包
    m_serialComm->setProtocolBasedParsing(true);
    
    logInfo("HCI-U Protocol parser initialized");
}
```

### 4. 处理响应

```cpp
void SerialTool::onFrameReceived(const QByteArray& frame)
{
    if (frame.isEmpty()) return;
    
    displayReceivedData(frame, true);
    
    // 使用 HCI-U 解析器解析
    HCIUProtocolFrameParser parser;
    
    if (!parser.validateFrame(frame)) {
        logError("HCI-U frame validation failed");
        return;
    }
    
    quint8 inf = parser.getINF(frame);
    quint8 seq = parser.getSEQ(frame);
    QByteArray data = parser.getDATA(frame);
    
    // 根据 INF 判断响应类型
    if (inf == HCIUCommand::RSP_ACK) {
        logInfo(QString("Command ACK, SEQ: %1").arg(seq));
        // 处理确认响应
    } else if (inf == HCIUCommand::RSP_NACK) {
        logError(QString("Command NACK, SEQ: %1").arg(seq));
        // 处理否定响应
    } else if (inf == HCIUCommand::MSG_NOTIFY) {
        logInfo("Received notification message");
        // 处理通知消息
    }
    
    // 处理数据
    if (!data.isEmpty()) {
        logDebug(QString("Data: %1").arg(data.toHex()));
    }
}
```

## API 参考

### 帧解析器方法

```cpp
// 创建解析器
HCIUProtocolFrameParser parser;

// 获取字段值
quint8 stx = parser.getSTX();           // 返回：0x02
quint8 inf = parser.getINF(frame);      // 返回 INF 字段
quint8 seq = parser.getSEQ(frame);      // 返回 SEQ 字段
quint8 dlen = parser.getDLEN(frame);    // 返回 DATA 长度
QByteArray data = parser.getDATA(frame);// 返回 DATA 数据
quint8 bcc = parser.getBCC(frame);      // 返回 BCC 校验值

// 验证帧
bool valid = parser.validateFrame(frame);

// 查找帧头
int pos = parser.findFrameHeader(buffer);

// 构建帧
QByteArray frame = HCIUProtocolFrameParser::buildFrame(inf, seq, data);
```

### 常量定义

```cpp
// 帧结构常量
HCIUProtocolFrameParser::STX_VALUE        // 0x02 - 帧头固定值
HCIUProtocolFrameParser::HEADER_SIZE      // 4 - 帧头大小
HCIUProtocolFrameParser::BCC_SIZE         // 1 - BCC 大小
HCIUProtocolFrameParser::MIN_FRAME_LENGTH // 5 - 最小帧长度
```

### 命令类型（在 HCIUCommand 命名空间中）

```cpp
HCIUCommand::CMD_READ    // 0x01 - 读命令
HCIUCommand::CMD_WRITE   // 0x02 - 写命令
HCIUCommand::CMD_QUERY   // 0x03 - 查询命令
HCIUCommand::CMD_CONTROL // 0x04 - 控制命令

HCIUCommand::RSP_ACK     // 0x80 - 确认响应
HCIUCommand::RSP_NACK    // 0x81 - 否定响应

HCIUCommand::MSG_NOTIFY  // 0xC0 - 通知消息
HCIUCommand::MSG_REPORT  // 0xC1 - 报告消息
```

## 示例：完整的请求 - 响应流程

```cpp
// 1. 发送读命令
void readRegister(quint16 address)
{
    QByteArray data;
    data.append(static_cast<char>((address >> 8) & 0xFF));
    data.append(static_cast<char>(address & 0xFF));
    
    QByteArray frame = HCIUProtocolFrameParser::buildFrame(
        HCIUCommand::CMD_READ,
        m_currentSeq++,  // 序列号递增
        data
    );
    
    m_serialComm->send(frame);
    logInfo(QString("Send read command: %1").arg(frame.toHex()));
}

// 2. 处理响应
void onFrameReceived(const QByteArray& frame)
{
    HCIUProtocolFrameParser parser;
    
    if (!parser.validateFrame(frame)) {
        logError("Invalid frame");
        return;
    }
    
    quint8 inf = parser.getINF(frame);
    quint8 seq = parser.getSEQ(frame);
    QByteArray data = parser.getDATA(frame);
    
    // 检查是否是期望的响应
    if (inf == HCIUCommand::RSP_ACK) {
        if (data.size() >= 2) {
            quint16 value = (static_cast<quint8>(data[0]) << 8) |
                           static_cast<quint8>(data[1]);
            logInfo(QString("Register value: %1").arg(value));
        }
    } else if (inf == HCIUCommand::RSP_NACK) {
        logError("Command rejected");
    }
}
```

## BCC 校验示例

假设发送帧：`02 01 05 03 10 20 30 XX`

计算 BCC：
```
BCC = INF ^ SEQ ^ DLEN ^ DATA[0] ^ DATA[1] ^ DATA[2]
    = 0x01 ^ 0x05 ^ 0x03 ^ 0x10 ^ 0x20 ^ 0x30
    = 0x01 ^ 0x05 = 0x04
    = 0x04 ^ 0x03 = 0x07
    = 0x07 ^ 0x10 = 0x17
    = 0x17 ^ 0x20 = 0x37
    = 0x37 ^ 0x30 = 0x07
```

所以完整帧为：`02 01 05 03 10 20 30 07`

## 特性

✅ **自动分包**：基于协议格式精确识别帧边界  
✅ **BCC 校验**：自动验证数据完整性  
✅ **粘包处理**：正确处理连续到达的多帧  
✅ **帧头同步**：自动查找并对齐帧头  
✅ **构建辅助**：提供便捷的帧构建方法  
✅ **字段访问**：完整的字段访问 API  

## 注意事项

1. **序列号管理**：SEQ 字段需要应用程序自行管理（通常递增）
2. **INF 定义**：根据实际协议文档修改 `HCIUCommand` 中的定义
3. **数据编码**：DATA 字段的编码格式由应用层协议定义
4. **超时处理**：建议实现请求超时机制（SEQ 匹配）
