# Modbus RTU 串口调试工具实现计划

## 项目概述

基于 Qt6 Industrial Framework 框架，开发一个完整可用的 Modbus RTU 串口调试工具，包含简洁的串口调试界面、完善的 Modbus RTU 协议实现和串口控制功能。

## 核心功能需求

### 1. 串口配置与通信
- 串口端口扫描与选择
- 波特率、数据位、停止位、校验位配置
- 串口打开/关闭控制
- 实时连接状态显示

### 2. Modbus RTU 协议支持
- **功能码支持**：
  - 0x01 读线圈状态
  - 0x02 读离散量输入
  - 0x03 读保持寄存器
  - 0x04 读输入寄存器
  - 0x05 写单个线圈
  - 0x06 写单个寄存器
  - 0x0F 写多个线圈
  - 0x10 写多个寄存器
- CRC16 校验计算与验证
- 帧格式封装与解析
- 超时与重试机制
- 错误码解析

### 3. 用户界面（经典串口调试工具风格）
- **串口配置区**：端口选择、波特率等参数设置
- **发送区**：
  - HEX/ASCII 发送切换
  - Modbus 命令快捷面板（功能码选择、地址设置、数据输入）
  - 发送历史记录
  - 定时发送功能
- **接收区**：
  - HEX/ASCII 显示切换
  - 时间戳显示
  - 自动滚动控制
  - 接收统计
- **统计区**：
  - 发送/接收字节数统计
  - 错误计数
  - 清空统计按钮

### 4. 日志与调试
- 使用框架的 LogManager 记录操作日志
- 通信数据原始报文记录
- 协议解析过程日志
- 错误日志记录

## 实现步骤

### 阶段 1：完善 Modbus RTU 协议类

#### 1.1 创建 Modbus RTU 协议头文件
**文件**: `src/protocol/ModbusRTU/ModbusRTUProtocol.h`

**内容**：
- `ModbusFunctionCode` 枚举（支持的功能码）
- `ModbusErrorCode` 枚举（常见错误码）
- `ModbusRTUFrame` 结构体（帧结构）
- `ModbusRTUProtocol` 类声明
  - 编码/解码功能
  - CRC16 计算
  - 帧验证
  - 错误处理

#### 1.2 实现 Modbus RTU 协议类
**文件**: `src/protocol/ModbusRTU/ModbusRTUProtocol.cpp`

**内容**：
- `encode()` - 根据功能码封装 Modbus RTU 帧
- `decode()` - 解析接收到的 Modbus RTU 帧
- `validate()` - CRC16 校验
- `calculateCRC16()` - CRC16 算法实现
- 各功能码的具体实现：
  - `buildReadCoilsRequest()` / `parseReadCoilsResponse()`
  - `buildReadRegistersRequest()` / `parseReadRegistersResponse()`
  - `buildWriteSingleCoilRequest()` / `parseWriteSingleCoilResponse()`
  - `buildWriteSingleRegisterRequest()` / `parseWriteSingleRegisterResponse()`
  - `buildWriteMultipleCoilsRequest()` / `parseWriteMultipleCoilsResponse()`
  - `buildWriteMultipleRegistersRequest()` / `parseWriteMultipleRegistersResponse()`
- 错误码解析函数

#### 1.3 更新 CMakeLists.txt
**文件**: `src/protocol/CMakeLists.txt`

添加 `ModbusRTUProtocol.h` 和 `ModbusRTUProtocol.cpp` 到源文件列表

### 阶段 2：增强串口通信类

#### 2.1 增强 SerialCommunication 类
**文件**: `src/communication/SerialCommunication/SerialCommunication.h` 和 `.cpp`

**新增功能**：
- `setReadTimeout()` / `getReadTimeout()` - 读取超时设置
- `setWriteTimeout()` / `getWriteTimeout()` - 写入超时设置
- `setRetryCount()` / `getRetryCount()` - 重试次数设置
- `sendWithRetry()` - 带重试的发送
- `receiveWithTimeout()` - 带超时的接收
- 信号：`frameReceived()` - 完整帧接收完成信号

#### 2.2 实现异步读取机制
- 使用 `readyRead` 信号进行数据接收
- 实现帧完整性检测（3.5 个字符时间间隔）
- 数据缓冲与帧组装

### 阶段 3：创建串口调试工具界面

#### 3.1 创建主界面 UI 文件
**文件**: `ui/SerialTool/SerialTool.ui`

**界面布局**：
```
+----------------------------------------------------------+
|  串口配置区                                                |
|  [端口选择 ▼] [波特率 ▼] [数据位 ▼] [停止位 ▼] [校验位 ▼]  |
|  [打开串口] [关闭串口]           状态：● 已连接/○ 未连接   |
+----------------------------------------------------------+
|  发送设置区                                                |
|  □ HEX 发送  □ ASCII 发送  □ 显示时间戳  □ 自动滚动        |
|  [清空接收区] [保存数据] [导入配置] [导出配置]             |
+----------------------------------------------------------+
|  Modbus 操作区                                             |
|  从站地址：[__]  功能码：[03 读保持寄存器 ▼]              |
|  起始地址：[____]  寄存器数量：[____]                     |
|  数据：[________________________________] (写操作时使用)   |
|  [发送] [添加到快捷命令]                                  |
+----------------------------------------------------------+
|  接收数据显示区                                            |
|  +----------------------------------------------------+  |
|  | [时间戳] 接收：01 03 04 00 64 00 01 B5 CD          |  |
|  | [时间戳] 发送：01 03 00 00 00 01 84 0A             |  |
|  | ...                                                |  |
|  +----------------------------------------------------+  |
+----------------------------------------------------------+
|  发送数据区                                                |
|  +----------------------------------------------------+  |
|  | [输入要发送的数据...]                              |  |
|  +----------------------------------------------------+  |
|  [发送] □ 定时发送 [____] ms                            |
+----------------------------------------------------------+
|  统计区                                                    |
|  发送：______ 字节  接收：______ 字节  错误：______ 次    |
|  [清空统计]                                              |
+----------------------------------------------------------+
|  状态栏：就绪 | 波特率：9600 | 端口：COM1 | CRC 错误：0    |
+----------------------------------------------------------+
```

#### 3.2 创建界面对应的头文件
**文件**: `ui/SerialTool/SerialTool.h`

**类声明**：
- `SerialTool` 类（继承 QMainWindow）
- 串口配置相关槽函数
- Modbus 命令构建与发送
- 数据接收与显示
- 统计功能
- 日志记录

#### 3.3 创建界面实现文件
**文件**: `ui/SerialTool/SerialTool.cpp`

**实现内容**：
- 串口扫描与初始化
- 串口参数配置
- 打开/关闭串口逻辑
- Modbus 命令构建（根据用户输入生成协议帧）
- 发送数据（支持 HEX/ASCII 两种模式）
- 接收数据处理与显示
- 统计功能实现
- 日志记录集成
- 配置保存/加载

#### 3.4 创建 CMakeLists.txt
**文件**: `ui/SerialTool/CMakeLists.txt`

### 阶段 4：创建快捷命令面板（可选增强功能）

#### 4.1 创建快捷命令管理类
**文件**: `ui/SerialTool/QuickCommandManager.h/.cpp`

**功能**：
- 保存常用 Modbus 命令
- 快捷命令列表显示
- 一键发送快捷命令
- 命令导入/导出

### 阶段 5：集成到主应用

#### 5.1 修改 main.cpp
**文件**: `apps/main.cpp`

**修改内容**：
- 启动时显示 SerialTool 窗口而不是 MainWindow
- 或者创建菜单选择启动哪个工具

#### 5.2 更新 CMakeLists.txt
**文件**: `apps/CMakeLists.txt`

添加 SerialTool 到可执行文件

### 阶段 6：测试与优化

#### 6.1 单元测试
**文件**: `tests/test_modbus_protocol.cpp`

**测试内容**：
- CRC16 计算正确性
- 各功能码编码/解码正确性
- 帧验证逻辑
- 错误处理

#### 6.2 集成测试
- 使用虚拟串口软件（如 com0com）进行测试
- 验证 Modbus 通信流程
- 压力测试（大量数据收发）

#### 6.3 性能优化
- 优化大数据量显示（使用模型/视图）
- 优化日志写入（异步写入）
- 优化内存使用

## 文件结构

```
TemplateQtHost/
├── src/
│   ├── protocol/
│   │   ├── ModbusRTU/
│   │   │   ├── ModbusRTUProtocol.h       # Modbus RTU 协议类
│   │   │   └── ModbusRTUProtocol.cpp
│   │   └── CMakeLists.txt (更新)
│   └── communication/
│       └── SerialCommunication/
│           ├── SerialCommunication.h (增强)
│           └── SerialCommunication.cpp (增强)
├── ui/
│   └── SerialTool/
│       ├── SerialTool.ui               # 界面设计
│       ├── SerialTool.h                # 界面类
│       ├── SerialTool.cpp              # 界面实现
│       ├── QuickCommandManager.h       # 快捷命令管理（可选）
│       ├── QuickCommandManager.cpp
│       └── CMakeLists.txt
├── apps/
│   └── main.cpp (修改)
├── tests/
│   └── test_modbus_protocol.cpp        # 协议测试
└── docs/
    └── MODBUS_RTU_TOOL_GUIDE.md        # 使用文档
```

## 技术要点

### Modbus RTU 帧格式
```
[从站地址 (1 字节)] [功能码 (1 字节)] [数据 (N 字节)] [CRC16 (2 字节)]
```

### CRC16 算法
- 多项式：0x8005
- 初始值：0xFFFF
- 输入数据反转
- 输出数据反转
- 最终异或值：0x0000

### 帧间隔处理
- 3.5 个字符时间作为帧间隔判据
- 使用定时器检测帧完整性

### 日志记录策略
- 使用框架的 LogManager
- 协议层记录解析日志
- 通信层记录原始报文
- 界面层记录用户操作

## 验收标准

1. ✅ 能够扫描并列出所有可用串口
2. ✅ 能够正确配置串口参数并打开/关闭串口
3. ✅ 支持所有标准 Modbus RTU 功能码
4. ✅ CRC16 计算与验证正确
5. ✅ 能够正确编码和解码 Modbus RTU 帧
6. ✅ 界面简洁美观，符合串口调试工具使用习惯
7. ✅ HEX/ASCII 模式切换正常
8. ✅ 数据统计准确
9. ✅ 日志记录完整
10. ✅ 长时间运行稳定，无内存泄漏
11. ✅ 能够与真实 Modbus 设备正常通信

## 预计工作量

- 协议类实现：4-6 小时
- 串口通信增强：2-3 小时
- 界面设计与实现：6-8 小时
- 集成与测试：3-4 小时
- 文档编写：1-2 小时
- **总计**: 16-23 小时

## 后续扩展

1. Modbus TCP 支持
2. 多串口同时监控
3. 数据曲线显示
4. 脚本自动化功能
5. PLC 特定协议支持
