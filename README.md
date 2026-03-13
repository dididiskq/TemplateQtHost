# Qt6 工业级多线程上位机通用框架

## 项目简介

基于 Qt6 + CMake 构建的高性能、高可靠、易扩展的工业级上位机通用框架。

## 核心特性

- ✅ **多线程架构**: 完善的线程池管理，UI 与业务逻辑完全分离
- ✅ **高性能通讯**: 支持串口、TCP/UDP、CAN、Modbus 等多种通讯方式
- ✅ **协议框架**: 可插拔的协议解析器，支持自定义协议
- ✅ **数据处理**: 零拷贝、内存池、批量处理等优化技术
- ✅ **界面优化**: 数据节流、采样、异步加载，海量数据不卡顿
- ✅ **日志系统**: 异步日志、日志轮转、多目标输出
- ✅ **设备管理**: 多设备并发控制，设备状态监控
- ✅ **插件化**: 支持动态插件加载，易于扩展

## 技术栈

- **Qt 版本**: Qt 6.5+ LTS
- **构建系统**: CMake 3.20+
- **编程语言**: C++17
- **开发环境**: Qt Creator / VS Code

## 目录结构

```
TemplateQtHost/
├── apps/              # 应用程序入口
├── src/               # 源代码
│   ├── core/          # 核心模块 (线程池、事件总线)
│   ├── communication/ # 通讯模块
│   ├── protocol/      # 协议模块
│   ├── data/          # 数据处理
│   ├── device/        # 设备管理
│   ├── logger/        # 日志系统
│   ├── config/        # 配置管理
│   └── alarm/         # 报警管理
├── ui/                # 界面模块
├── resources/         # 资源文件
├── tests/             # 单元测试
└── docs/              # 文档
```

## 快速开始

### 前置要求

- Qt 6.5+ (包含 Charts, DataVisualization 模块)
- CMake 3.20+
- C++17 兼容的编译器 (MSVC 2019+, GCC 9+, Clang 9+)

### 编译步骤

```bash
# 克隆项目
git clone <repository-url>
cd TemplateQtHost

# 创建构建目录
mkdir build && cd build

# 配置项目
cmake .. -DCMAKE_PREFIX_PATH=/path/to/Qt6

# 编译
cmake --build . --config Release

# 运行
./bin/TemplateQtHost
```

### Windows (PowerShell)

```powershell
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -DCMAKE_PREFIX_PATH="C:/Qt/6.5.3/msvc2019_64"
cmake --build . --config Release
```

## 模块说明

### 1. 核心模块 (core)

- **ThreadManager**: 线程池和工作线程管理
- **EventBus**: 全局事件总线
- **Singleton**: 单例模式基类

### 2. 通讯模块 (communication)

- **AbstractCommunication**: 通讯抽象基类
- **SerialCommunication**: 串口通讯
- **NetworkCommunication**: 网络通讯 (TCP/UDP)

### 3. 协议模块 (protocol)

- **AbstractProtocol**: 协议抽象层
- **ModbusProtocol**: Modbus RTU/TCP
- **ProtocolFactory**: 协议工厂

### 4. 数据处理 (data)

- **DataPipeline**: 数据管道
- **CircularBuffer**: 环形缓冲区
- **DataCache**: 数据缓存

### 5. 日志系统 (logger)

- **LogManager**: 日志管理器
- **LogWriter**: 日志写入器
- **LogRotator**: 日志轮转

## 使用示例

### 日志系统

```cpp
#include <logger/LogManager.h>

auto* logger = LogManager::instance();
logger->info("Application started");
logger->debug("Debug message");
logger->error("Error occurred");
```

### 线程池

```cpp
#include <core/ThreadManager.h>

auto* threadMgr = ThreadManager::instance();
threadMgr->postTask([]() {
    // 在工作线程执行
    qDebug() << "Running in worker thread";
});
```

### 通讯使用

```cpp
#include <communication/SerialCommunication.h>

auto* serial = new SerialCommunication(this);
connect(serial, &SerialCommunication::dataReceived,
        [](const QByteArray& data) {
    qDebug() << "Received:" << data;
});

serial->setPortName("COM1");
serial->setBaudRate(QSerialPort::Baud9600);
serial->connect();
```

## 开发规范

- 遵循 Qt 编码规范
- 使用 Clang-Format 格式化代码
- 公共 API 必须包含 Doxygen 注释
- 单元测试覆盖率 >80%

## 测试

```bash
cd build
ctest --config Release
```

## 许可证

MIT License

## 贡献

欢迎提交 Issue 和 Pull Request！

## 联系方式

- Email: your.email@example.com
- GitHub: Issues/Discussions
