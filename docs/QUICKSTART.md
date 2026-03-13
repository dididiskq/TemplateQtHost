# Qt6 Industrial Framework - 快速开始指南

## 环境要求

### 必需软件
- **Qt 6.5+**: 包含以下模块
  - Qt Core
  - Qt Gui
  - Qt Widgets
  - Qt Network
  - Qt SerialBus
  - Qt Concurrent
  - Qt Charts
  - Qt DataVisualization
- **CMake 3.20+**
- **编译器**: 
  - Windows: MSVC 2019+
  - Linux: GCC 9+ / Clang 9+
  - macOS: Clang 12+

## 编译步骤

### Windows (PowerShell)

```powershell
# 1. 设置环境变量
$env:QT_DIR = "C:/Qt/6.5.3/msvc2019_64"

# 2. 创建构建目录
mkdir build
cd build

# 3. 配置 CMake
cmake .. `
    -G "Visual Studio 17 2022" `
    -DCMAKE_PREFIX_PATH="$env:QT_DIR" `
    -DCMAKE_BUILD_TYPE=Release

# 4. 编译
cmake --build . --config Release --parallel

# 5. 运行
.\bin\Release\TemplateQtHost.exe
```

### Linux

```bash
# 1. 设置环境变量
export QT_DIR=/opt/Qt/6.5.3/gcc_64

# 2. 创建构建目录
mkdir build && cd build

# 3. 配置 CMake
cmake .. \
    -DCMAKE_PREFIX_PATH=$QT_DIR \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

# 4. 编译
cmake --build . --config Release --parallel $(nproc)

# 5. 运行
./bin/TemplateQtHost
```

## 项目结构

```
TemplateQtHost/
├── src/                    # 源代码
│   ├── core/              # 核心模块
│   │   ├── ThreadManager/ # 线程池管理
│   │   └── EventBus/      # 事件总线
│   ├── communication/     # 通讯模块
│   ├── protocol/          # 协议模块
│   ├── data/              # 数据处理
│   ├── device/            # 设备管理
│   ├── logger/            # 日志系统
│   ├── config/            # 配置管理
│   └── alarm/             # 报警管理
├── ui/                     # 界面模块
├── apps/                   # 应用程序
├── tests/                  # 单元测试
└── docs/                   # 文档
```

## 核心模块使用示例

### 1. 日志系统

```cpp
#include <logger/LogManager.h>

// 初始化
auto* logger = LogManager::instance();
logger->initialize("logs", LogLevel::Debug);

// 使用
logger->info("Application started");
logger->debug("Debug message");
logger->error("Error occurred");
```

### 2. 线程池

```cpp
#include <core/ThreadManager.h>

// 初始化
auto* threadMgr = ThreadManager::instance();
threadMgr->initialize(4);  // 4 个工作线程

// 提交任务
threadMgr->postTask([]() {
    qDebug() << "Running in worker thread";
});

// 提交高优先级任务
threadMgr->postTask([]() {
    qDebug() << "High priority task";
}, 10);  // 优先级 10
```

### 3. 事件总线

```cpp
#include <core/EventBus.h>

auto* eventBus = EventBus::instance();

// 订阅主题
eventBus->subscribe("device/data", this, &MyClass::onDeviceData);

// 发布消息
eventBus->publish("device/data", QVariant("Hello"));
```

### 4. 配置管理

```cpp
#include <config/ConfigManager.h>

auto* config = ConfigManager::instance();
config->load("config.ini");

// 读取配置
QString name = config->getValue<QString>("app/name");
int port = config->getValue<int>("network/port", 8080);

// 写入配置
config->set("app/language", "zh_CN");
config->save();
```

## 运行测试

```bash
cd build
ctest --config Release
```

## 常见问题

### Q: 找不到 Qt6 模块
A: 确保 `CMAKE_PREFIX_PATH` 指向正确的 Qt 安装目录

### Q: 编译时出现 MOC 错误
A: 确保启用了 `CMAKE_AUTOMOC`

### Q: 运行时找不到 DLL
A: 将 Qt 的 bin 目录添加到 PATH 环境变量

## 下一步

- 阅读 [CODING_STYLE.md](CODING_STYLE.md) 了解编码规范
- 查看 docs/ 目录下的详细文档
- 运行示例程序熟悉框架

## 获取帮助

- GitHub Issues
- 开发者邮件列表
- Qt 论坛
