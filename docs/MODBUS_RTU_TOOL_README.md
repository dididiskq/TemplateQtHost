# Modbus RTU 串口调试工具 - 编译与使用说明

## 项目概述

已成功创建完整的 Modbus RTU 串口调试工具，基于 Qt6 Industrial Framework 框架实现。

## 已完成的功能

### 1. Modbus RTU 协议实现 (`src/protocol/ModbusRTU/`)
- ✅ CRC16 校验计算与验证
- ✅ 支持 8 个标准 Modbus 功能码：
  - 0x01 读线圈状态
  - 0x02 读离散量输入
  - 0x03 读保持寄存器
  - 0x04 读输入寄存器
  - 0x05 写单个线圈
  - 0x06 写单个寄存器
  - 0x0F 写多个线圈
  - 0x10 写多个寄存器
- ✅ 帧编码与解码
- ✅ 错误码解析

### 2. 增强的串口通信 (`src/communication/SerialCommunication/`)
- ✅ 超时控制（读取/写入）
- ✅ 自动重试机制
- ✅ 帧检测与组装（基于 3.5 字符时间间隔）
- ✅ 异步数据接收
- ✅ 信号：frameReceived(), frameTimeout()

### 3. 串口调试工具界面 (`ui/SerialTool/`)
- ✅ 串口配置区（端口、波特率、数据位、停止位、校验位）
- ✅ Modbus 操作面板（从站地址、功能码、起始地址、数量）
- ✅ 发送/接收设置（HEX/ASCII 切换、时间戳、自动滚动）
- ✅ 接收数据显示区（带颜色区分的发送/接收）
- ✅ 自定义数据发送区
- ✅ 定时发送功能
- ✅ 统计功能（发送/接收字节数、错误次数）
- ✅ 数据保存功能
- ✅ 日志记录集成

### 4. 单元测试 (`tests/test_modbus_protocol.cpp`)
- ✅ CRC16 计算测试
- ✅ 各功能码请求构建测试
- ✅ 响应解码测试
- ✅ 错误处理测试
- ✅ 帧验证测试

## 编译说明

### 前提条件
1. Qt 6.5 或更高版本已安装
2. Qt SerialPort 模块已安装
3. CMake 3.20 或更高版本
4. MinGW 或 MSVC 编译器

### 编译步骤

#### Windows (MinGW)
```bash
cd d:\pro\qt6Pro\TemplateQtHost
mkdir build
cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/mingw_64"
cmake --build . --config Release
```

#### Windows (MSVC)
```bash
cd d:\pro\qt6Pro\TemplateQtHost
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2019_64"
cmake --build . --config Release
```

#### Linux
```bash
cd /path/to/TemplateQtHost
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH="/opt/Qt/6.x.x/gcc_64"
make -j$(nproc)
```

### 运行程序

编译成功后，可执行文件位置：
- **Windows**: `build/bin/SerialTool.exe` 或 `build/apps/Release/SerialTool.exe`
- **Linux**: `build/bin/SerialTool`

运行：
```bash
# Windows
cd build\bin
SerialTool.exe

# Linux
cd build/bin
./SerialTool
```

## 使用说明

### 1. 基本串口操作
1. 启动程序后，在"串口配置"区选择串口号
2. 设置波特率、数据位、停止位、校验位
3. 点击"打开串口"按钮
4. 状态栏显示"已连接 ●"表示连接成功

### 2. Modbus 通信
1. 设置从站地址（1-247）
2. 选择功能码：
   - 读操作：03 读保持寄存器、04 读输入寄存器、01 读线圈、02 读离散量
   - 写操作：06 写单个寄存器、05 写单个线圈
3. 设置起始地址和数量
4. 写操作时在"数据"栏输入值
5. 点击"发送"按钮

### 3. 自定义数据发送
1. 在"发送数据"区输入要发送的数据
2. HEX 模式：输入空格分隔的十六进制值，如 `01 03 00 00 00 01 84 0A`
3. ASCII 模式：直接输入文本
4. 可启用"定时发送"实现自动循环发送

### 4. 数据显示
- **HEX 显示**：以十六进制格式显示数据
- **ASCII 显示**：以文本格式显示数据
- **时间戳**：每条消息前显示接收/发送时间
- **颜色区分**：接收消息显示为蓝色，发送消息显示为绿色

### 5. 日志记录
所有操作都会通过 LogManager 记录到日志文件：
- 日志目录：`logs/`
- 日志级别：可通过命令行参数 `-l` 设置
- 日志内容：操作日志、通信数据、错误信息

## 文件结构

```
TemplateQtHost/
├── src/
│   ├── protocol/
│   │   ├── ModbusRTU/
│   │   │   ├── ModbusRTUProtocol.h       # Modbus RTU 协议类头文件
│   │   │   └── ModbusRTUProtocol.cpp     # Modbus RTU 协议类实现
│   │   ├── AbstractProtocol.h
│   │   └── CMakeLists.txt
│   └── communication/
│       └── SerialCommunication/
│           ├── SerialCommunication.h     # 增强版串口通信类
│           └── SerialCommunication.cpp
├── ui/
│   └── SerialTool/
│       ├── SerialTool.ui                 # 界面设计文件
│       ├── SerialTool.h                  # 界面类头文件
│       ├── SerialTool.cpp                # 界面类实现
│       └── CMakeLists.txt
├── tests/
│   └── test_modbus_protocol.cpp          # Modbus 协议单元测试
├── apps/
│   └── main.cpp                          # 主程序入口（已修改为启动 SerialTool）
└── docs/
    └── MODBUS_RTU_TOOL_README.md         # 本文档
```

## 技术特性

### Modbus RTU 帧格式
```
[从站地址 (1 字节)] [功能码 (1 字节)] [数据 (N 字节)] [CRC16 (2 字节)]
```

### CRC16 算法参数
- 多项式：0x8005
- 初始值：0xFFFF
- 输入数据反转：是
- 输出数据反转：是
- 最终异或值：0x0000

### 帧检测机制
- 使用定时器检测帧间隔（默认 50ms）
- 自动组装完整帧
- 通过 `frameReceived` 信号通知完整帧到达

## 故障排除

### 1. 无法打开串口
- 检查串口是否被其他程序占用
- 确认串口号正确
- 检查串口权限（Linux 下可能需要 sudo）

### 2. 通信无响应
- 检查从站地址是否正确
- 检查波特率等参数是否与设备匹配
- 检查接线是否正确（TX/RX 交叉连接）
- 使用 HEX 显示查看原始数据

### 3. CRC 错误
- 检查数据传输是否完整
- 检查是否有干扰
- 调整帧超时时间

### 4. 日志不记录
- 检查日志级别设置
- 确认 logs 目录存在且有写权限
- 查看命令行输出

## 下一步扩展

1. **快捷命令管理**：保存和加载常用 Modbus 命令
2. **数据曲线显示**：实时显示寄存器值变化趋势
3. **多串口监控**：同时监控多个串口通信
4. **脚本支持**：使用 Lua 或 Python 编写自动化脚本
5. **Modbus TCP**：增加网络通信支持
6. **设备发现**：自动扫描网络上的 Modbus 设备

## 许可证

与主项目保持一致。

## 技术支持

如有问题，请查看：
1. Qt 文档：https://doc.qt.io/qt-6/
2. Modbus 规范：https://modbus.org/specs.php
