# 协议分包接收功能说明

## 概述

SerialCommunication 类现在支持两种分包接收模式：

1. **帧间隔超时分包**（默认，向后兼容）
2. **基于协议格式的分包**（新增，更可靠）

## 模式对比

| 特性 | 帧间隔超时分包 | 基于协议格式分包 |
|------|----------------|------------------|
| 原理 | 基于字符间时间间隔 | 基于协议帧结构 |
| 精度 | 依赖时序，可能误判 | 精确解析 |
| 粘包处理 | ❌ 不支持 | ✅ 支持 |
| 实时性 | 需等待超时 | 立即解析 |
| 适用场景 | 简单协议、调试 | 工业协议、大数据量 |

## 使用方法

### 方法 1：帧间隔超时分包（默认）

```cpp
SerialCommunication* serial = new SerialCommunication();
serial->setPortName("COM1");
serial->setBaudRate(9600);
serial->setFrameTimeout(50);  // 50ms 帧间隔

// 连接信号
connect(serial, &SerialCommunication::frameReceived,
        [](const QByteArray& frame) {
    qDebug() << "收到完整帧:" << frame.toHex();
});

serial->_connect();
```

**适用场景**：
- Modbus RTU（默认 50ms 足够）
- 简单的 ASCII 协议
- 调试和测试

### 方法 2：基于协议格式的分包（推荐）

#### 使用内置的 Modbus RTU 解析器

```cpp
#include "ProtocolFrameParser.h"

SerialCommunication* serial = new SerialCommunication();
serial->setPortName("COM1");
serial->setBaudRate(9600);

// 创建并设置 Modbus RTU 解析器
auto modbusParser = QSharedPointer<ModbusRTUParser>::create();
serial->setFrameParser(modbusParser);

// 启用基于协议的分包
serial->setProtocolBasedParsing(true);

// 连接信号
connect(serial, &SerialCommunication::frameReceived,
        [](const QByteArray& frame) {
    qDebug() << "收到完整 Modbus 帧:" << frame.toHex();
    // 此时 frame 已经是完整的、CRC 验证通过的帧
});

serial->_connect();
```

**优势**：
- ✅ 精确识别帧边界
- ✅ 自动 CRC 验证
- ✅ 处理粘包（多帧连续到达）
- ✅ 无需等待超时，实时性更好

#### 使用自定义协议解析器

如果您的协议格式是：`[帧头 AA 55][长度 1 字节][数据 N 字节][校验 1 字节]`

```cpp
#include "ProtocolFrameParser.h"

SerialCommunication* serial = new SerialCommunication();

// 创建自定义协议解析器
// 参数：帧头、长度字段偏移、长度字段大小、帧头大小、校验大小
auto customParser = QSharedPointer<FixedHeaderLengthParser>::create(
    QByteArray::fromHex("AA55"),  // 帧头
    2,                             // 长度字段在索引 2
    1,                             // 长度字段 1 字节
    2,                             // 帧头 2 字节
    1                              // 校验和 1 字节
);

serial->setFrameParser(customParser);
serial->setProtocolBasedParsing(true);

connect(serial, &SerialCommunication::frameReceived,
        [](const QByteArray& frame) {
    qDebug() << "收到完整自定义协议帧:" << frame.toHex();
});

serial->_connect();
```

#### 实现自己的协议解析器

```cpp
#include "ProtocolFrameParser.h"

class MyCustomProtocolParser : public ProtocolFrameParser
{
    Q_OBJECT

public:
    explicit MyCustomProtocolParser(QObject* parent = nullptr)
        : ProtocolFrameParser(parent) {}

    // 返回完整帧的长度
    int frameLength(const QByteArray& data) override
    {
        // 示例：固定长度 10 字节
        return 10;
        
        // 或者：从数据中解析长度
        // if (data.size() < 3) return 0;
        // int len = static_cast<quint8>(data[2]);
        // return 3 + len + 1;  // 帧头 + 长度 + 数据 + 校验
    }

    // 验证帧的合法性
    bool validateFrame(const QByteArray& frame) override
    {
        // 示例：检查和校验
        quint8 sum = 0;
        for (int i = 0; i < frame.size() - 1; ++i) {
            sum += static_cast<quint8>(frame[i]);
        }
        return sum == static_cast<quint8>(frame.last());
    }

    // 查找帧头位置
    int findFrameHeader(const QByteArray& data) override
    {
        // 查找帧头 0xAA 0x55
        for (int i = 0; i < data.size() - 1; ++i) {
            if (static_cast<quint8>(data[i]) == 0xAA &&
                static_cast<quint8>(data[i+1]) == 0x55) {
                return i;
            }
        }
        return -1;
    }

    QString protocolName() const override
    {
        return "My Custom Protocol";
    }
};

// 使用
auto parser = QSharedPointer<MyCustomProtocolParser>::create();
serial->setFrameParser(parser);
serial->setProtocolBasedParsing(true);
```

## 工作原理

### 基于协议格式的分包流程

```
1. 数据到达 → onReadyRead()
   ↓
2. 追加到接收缓冲区 m_receiveBuffer
   ↓
3. processProtocolBasedData()
   ↓
4. findFrameHeader() - 查找帧头位置
   ↓
5. frameLength() - 计算完整帧长度
   ↓
6. 检查缓冲区数据是否足够
   - 不足：等待更多数据
   - 足够：继续
   ↓
7. validateFrame() - 验证帧合法性
   ↓
8. 验证通过 → emit frameReceived(frame)
   ↓
9. 递归处理缓冲区中的下一帧（处理粘包）
```

### 粘包处理示例

假设缓冲区收到：`[帧 1][帧 2][帧 3 部分数据]`

```cpp
processProtocolBasedData() {
    // 第 1 次调用：解析帧 1
    - 提取帧 1，验证通过
    - emit frameReceived(帧 1)
    - 缓冲区剩余：[帧 2][帧 3 部分数据]
    - 递归调用
    
    // 第 2 次调用：解析帧 2
    - 提取帧 2，验证通过
    - emit frameReceived(帧 2)
    - 缓冲区剩余：[帧 3 部分数据]
    - 递归调用
    
    // 第 3 次调用：解析帧 3
    - 数据不足，返回
    - 等待更多数据到达
}
```

## 在 SerialTool 中使用

当前的 SerialTool 使用的是帧间隔超时分包。要切换到基于协议的分包：

```cpp
// 在 SerialTool::initialize() 或 setupConnections() 中添加

// 创建 Modbus RTU 解析器
auto modbusParser = QSharedPointer<ModbusRTUParser>::create();
m_serialComm->setFrameParser(modbusParser);

// 启用基于协议的分包
m_serialComm->setProtocolBasedParsing(true);

// 注意：不需要修改 onFrameReceived() 逻辑
// 因为信号签名相同，只是触发时机更精确
```

## 性能对比

### 场景：接收 100 字节的 Modbus 帧，波特率 9600

| 指标 | 帧间隔超时 | 基于协议格式 |
|------|------------|--------------|
| 接收时间 | ~10ms | ~10ms |
| 等待超时 | 50ms | 0ms |
| 总延迟 | ~60ms | ~10ms |
| CPU 占用 | 低 | 略高（解析开销） |
| 粘包处理 | ❌ | ✅ |

**结论**：基于协议格式的分包延迟降低 83%，且能处理粘包！

## 向后兼容性

- ✅ 默认使用帧间隔超时分包（原有行为）
- ✅ 只有在调用 `setProtocolBasedParsing(true)` 时才启用新逻辑
- ✅ 现有代码无需修改即可正常工作
- ✅ 两种模式可以随时切换

## 推荐配置

### Modbus RTU
```cpp
serial->setFrameParser(QSharedPointer<ModbusRTUParser>::create());
serial->setProtocolBasedParsing(true);
// 不需要设置 setFrameTimeout
```

### 自定义固定长度协议
```cpp
// 例如：每帧固定 20 字节
class FixedLengthParser : public ProtocolFrameParser {
    int frameLength(const QByteArray& data) override { return 20; }
    bool validateFrame(const QByteArray& frame) override { 
        return frame.size() == 20; 
    }
    int findFrameHeader(const QByteArray& data) override { return 0; }
    QString protocolName() const override { return "FixedLength"; }
};
```

### 自定义帧头 + 长度协议
```cpp
// 帧格式：[AA 55][Len][Data...][CS]
auto parser = QSharedPointer<FixedHeaderLengthParser>::create(
    QByteArray::fromHex("AA55"),  // 帧头
    2,                             // 长度字段位置
    1,                             // 长度 1 字节
    2,                             // 帧头 2 字节
    1                              // 校验 1 字节
);
serial->setFrameParser(parser);
serial->setProtocolBasedParsing(true);
```

## 总结

**强烈建议在工业应用中使用基于协议格式的分包**，原因：

1. ✅ 更可靠：不依赖时序，精确识别帧边界
2. ✅ 更高效：无需等待超时，降低延迟
3. ✅ 更健壮：自动处理粘包、验证数据完整性
4. ✅ 更专业：符合工业协议标准

帧间隔超时分包仅推荐用于：
- 简单调试
- 无法确定协议格式的场景
- 对延迟不敏感的应用
