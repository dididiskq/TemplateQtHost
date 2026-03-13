# Qt6 工业级多线程上位机通用框架设计规划

## 一、项目概述

### 1.1 框架目标
构建一个高性能、高可靠、易扩展的工业级上位机通用框架，基于 Qt6 + CMake，实现界面显示、数据处理、逻辑控制的清晰分离，支持多设备并发控制和海量数据流畅显示。

### 1.2 技术栈
- **Qt 版本**: Qt 6.x (LTS 版本推荐 6.5+)
- **构建系统**: CMake 3.20+
- **编程语言**: C++17/20
- **数据库**: SQLite/MySQL (可选)
- **日志**: Qt6 Logging + 自定义日志轮转
- **通信**: Serial/Network(TCP/UDP)/CAN/Modbus 等

---

## 二、系统架构设计

### 2.1 整体架构图
```
┌─────────────────────────────────────────────────────────────┐
│                      Presentation Layer                      │
│                    (UI 界面展示层)                            │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐            │
│  │  主窗口管理  │ │  自定义控件  │ │  数据可视化  │            │
│  └─────────────┘ └─────────────┘ └─────────────┘            │
└─────────────────────────────────────────────────────────────┘
                              ↕ (信号槽/事件总线)
┌─────────────────────────────────────────────────────────────┐
│                     Business Logic Layer                     │
│                   (业务逻辑处理层)                            │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐            │
│  │  设备管理器  │ │  协议处理层  │ │  数据处理引擎 │            │
│  └─────────────┘ └─────────────┘ └─────────────┘            │
└─────────────────────────────────────────────────────────────┘
                              ↕ (抽象接口)
┌─────────────────────────────────────────────────────────────┐
│                      Communication Layer                     │
│                    (通讯驱动适配层)                           │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐            │
│  │  Serial     │ │  Network    │ │  Custom HW  │            │
│  │  Controller │ │  Controller │ │  Adapter    │            │
│  └─────────────┘ └─────────────┘ └─────────────┘            │
└─────────────────────────────────────────────────────────────┘
                              ↕
┌─────────────────────────────────────────────────────────────┐
│                      Infrastructure Layer                    │
│                    (基础支撑层)                               │
│  ┌─────────────┐ ┌─────────────┐ ┌─────────────┐            │
│  │  日志系统   │ │  配置管理   │ │  线程池管理  │            │
│  └─────────────┘ └─────────────┘ └─────────────┘            │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 核心设计原则
1. **分层解耦**: 严格遵循分层架构，层与层之间通过接口/信号槽通信
2. **线程隔离**: UI 线程只负责显示，耗时操作全部在工作线程完成
3. **异步优先**: 所有 IO 操作采用异步模式，避免阻塞
4. **资源池化**: 线程池、连接池、内存池统一管理
5. **插件化**: 硬件驱动、协议解析支持动态插件加载

---

## 三、核心模块详细设计

### 3.1 线程池与工作线程管理模块 (ThreadManager)

#### 功能特性
- 全局线程池管理，避免频繁创建销毁线程
- 任务优先级队列
- 工作线程生命周期管理
- 线程亲和性设置 (Thread Affinity)
- 优雅关闭机制

#### 类设计
```cpp
// 核心类
class ThreadManager : public QObject
class WorkerThread : public QThread
class TaskQueue
class ThreadPool
```

#### 实现要点
- 使用 `QThreadStorage` 存储线程局部数据
- 任务队列支持优先级和 FIFO 混合调度
- 线程池大小根据 CPU 核心数动态调整

---

### 3.2 通讯控制模块 (Communication Framework)

#### 3.2.1 通讯基类抽象
```cpp
class AbstractCommunication : public QObject
{
    Q_OBJECT
public:
    // 同步/异步发送
    virtual bool send(const QByteArray& data, bool async = true) = 0;
    virtual QByteArray receive(int timeout = 1000) = 0;
    
    // 连接管理
    virtual bool connect() = 0;
    virtual void disconnect() = 0;
    virtual bool isConnected() const = 0;
    
signals:
    void dataReceived(const QByteArray& data);
    void connectionStatusChanged(bool connected);
    void errorOccurred(int code, const QString& message);
};
```

#### 3.2.2 具体实现类
1. **SerialCommunication** (串口通讯)
   - 支持多串口并发
   - 波特率、校验位等参数动态配置
   - 断线自动重连

2. **NetworkCommunication** (网络通讯)
   - TCP Client/Server
   - UDP 单播/组播
   - SSL/TLS 加密支持
   - 连接池管理

3. **CANCommunication** (CAN 总线)
   - 支持 CAN/CAN-FD
   - DBC 文件解析
   - 过滤器配置

4. **ModbusCommunication** (Modbus 协议)
   - RTU/TCP双模式
   - 主站/从站模式
   - 寄存器映射管理

#### 3.2.3 多路复用器
```cpp
class CommunicationMultiplexer : public QObject
{
    // 管理多个通讯通道
    // 支持广播、组播、单播
    // 自动路由响应数据到对应请求者
};
```

---

### 3.3 协议封装解析模块 (Protocol Framework)

#### 3.3.1 协议抽象层
```cpp
class AbstractProtocol : public QObject
{
    Q_OBJECT
public:
    // 数据封包
    virtual QByteArray encode(const QVariantMap& data) = 0;
    
    // 数据解包
    virtual QVariantMap decode(const QByteArray& data) = 0;
    
    // 协议验证
    virtual bool validate(const QByteArray& data) = 0;
    
signals:
    void protocolError(int code, const QString& message);
};
```

#### 3.3.2 协议工厂
```cpp
class ProtocolFactory
{
    // 根据配置/标识自动创建对应协议解析器
    // 支持动态注册自定义协议
};
```

#### 3.3.3 内置协议
- Modbus RTU/TCP
- Siemens S7
- Omron FINS
- Mitsubishi MC
- 自定义二进制协议
- JSON/XML 文本协议

#### 3.3.4 协议特性
- 粘包/拆包处理
- 校验和/CRC 验证
- 超时重传机制
- 请求 - 响应匹配 (使用序列号/事务 ID)

---

### 3.4 数据处理引擎模块 (Data Processing Engine)

#### 3.4.1 数据管道
```cpp
class DataPipeline : public QObject
{
    // 多级数据处理流水线
    // 支持过滤器、转换器、聚合器
    // 基于生产者 - 消费者模式
};
```

#### 3.4.2 实时数据处理
- 流式数据处理
- 窗口聚合 (滑动窗口、翻滚窗口)
- 实时统计 (平均值、最大值、最小值、标准差)

#### 3.4.3 数据缓存
```cpp
class CircularBuffer       // 环形缓冲区
class DataCacheManager     // 多级缓存管理
class TimeSeriesDatabase   // 时序数据存储
```

#### 3.4.4 数据优化策略
- **批量处理**: 累积一定量数据后批量处理，减少锁竞争
- **零拷贝**: 使用 `QSharedMemory`/`QMemoryMap` 减少数据复制
- **写时复制 (Copy-on-Write)**: Qt 隐式共享机制
- **无锁队列**: `QAtomicInteger` + `QQueue` 实现

---

### 3.5 界面显示模块 (UI Framework)

#### 3.5.1 主窗口架构
```cpp
class MainWindow : public QMainWindow
class WorkspaceManager      // 工作区管理
class DockWidgetManager     // 停靠窗口管理
class TabManager           // 标签页管理
```

#### 3.5.2 高性能数据显示
1. **实时曲线**
   - 使用 OpenGL/Vulkan 渲染
   - 支持百万级数据点流畅显示
   - 动态缩放、平移
   - 多 Y 轴支持

2. **数据表格**
   - 虚拟模型 (`QAbstractItemModel`)
   - 按需加载
   - 增量更新

3. **仪表盘/指示灯**
   - 自定义 QML 控件
   - 硬件加速渲染

#### 3.5.3 防卡顿优化
- **数据节流**: 限制 UI 更新频率 (如 30fps)
- **数据采样**: 大量数据时自动降采样显示
- **异步加载**: 使用 `QtConcurrent` 后台加载数据
- **模型视图分离**: 严格遵循 Model/View 模式

#### 3.5.4 主题与样式
- 支持亮色/暗色主题切换
- 样式表热加载
- DPI 自适应

---

### 3.6 日志系统模块 (Logging System)

#### 3.6.1 日志等级
- Trace (跟踪)
- Debug (调试)
- Info (信息)
- Warning (警告)
- Error (错误)
- Fatal (致命)

#### 3.6.2 日志特性
- 异步写入，不阻塞主线程
- 日志轮转 (按大小/时间/文件大小)
- 多目标输出 (文件/控制台/网络/数据库)
- 结构化日志 (JSON 格式)
- 日志压缩归档
- 关键日志双写备份

#### 3.6.3 日志类设计
```cpp
class LogManager : public QObject
class LogWriter          // 抽象写入器
class FileLogWriter
class NetworkLogWriter
class LogRotator
```

#### 3.6.4 性能追踪
- 自动记录函数执行时间
- 性能瓶颈分析
- 内存泄漏检测集成

---

### 3.7 配置管理模块 (Configuration Management)

#### 3.7.1 配置存储
- INI 文件 (Qt `QSettings`)
- JSON 文件
- XML 文件
- 数据库配置
- 注册表 (Windows)

#### 3.7.2 配置特性
- 配置热加载
- 配置校验
- 配置版本管理
- 配置导入导出
- 默认配置模板

#### 3.7.3 配置类
```cpp
class ConfigManager : public QObject
class ConfigWatcher      // 配置文件监控
class ConfigValidator    // 配置校验器
```

---

### 3.8 设备管理模块 (Device Management)

#### 3.8.1 设备抽象
```cpp
class AbstractDevice : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString deviceId READ deviceId WRITE setDeviceId)
    Q_PROPERTY(QString deviceName READ deviceName)
    Q_PROPERTY(DeviceStatus status READ status)
    
public:
    enum class DeviceStatus {
        Offline,
        Connecting,
        Online,
        Error,
        Maintenance
    };
    
    virtual bool initialize() = 0;
    virtual bool start() = 0;
    virtual void stop() = 0;
    virtual QVariantMap readData() = 0;
    virtual bool writeData(const QVariantMap& data) = 0;
};
```

#### 3.8.2 设备管理器
```cpp
class DeviceManager : public QObject
{
    // 设备注册/注销
    // 设备发现 (自动扫描)
    // 设备分组管理
    // 设备状态监控
    // 批量操作 (批量读取、批量写入)
};
```

#### 3.8.3 设备模板
- PLC 设备模板
- 传感器设备模板
- 执行器设备模板
- 视觉设备模板
- 机器人设备模板

---

### 3.9 事件总线模块 (Event Bus)

#### 功能特性
- 全局事件发布/订阅
- 事件过滤
- 事件优先级
- 异步事件处理
- 事件溯源 (可选)

#### 类设计
```cpp
class EventBus : public QObject
class Event
class EventFilter
```

---

### 3.10 报警与事件管理模块 (Alarm & Event)

#### 功能
- 报警条件配置
- 报警分级 (紧急、重要、一般、提示)
- 报警确认机制
- 报警历史记录
- 报警推送 (声光/邮件/短信)

#### 类设计
```cpp
class AlarmManager : public QObject
class AlarmItem
class AlarmRule
```

---

### 3.11 数据持久化模块 (Data Persistence)

#### 数据库支持
- SQLite (嵌入式)
- MySQL/PostgreSQL (服务端)
- TimescaleDB (时序数据)
- Redis (缓存)

#### ORM 封装
```cpp
class DatabaseManager
class QueryBuilder
class DataMapper
```

---

### 3.12 用户权限管理模块 (User & Permission)

#### 功能
- 用户登录/登出
- 角色管理
- 权限粒度控制 (菜单级、按钮级、数据级)
- 操作审计日志
- 密码策略

---

### 3.13 脚本引擎模块 (Script Engine)

#### 功能
- 内嵌 Python/JavaScript 引擎
- 脚本热加载
- 脚本沙箱
- API 绑定

---

### 3.14 诊断与监控模块 (Diagnostics & Monitoring)

#### 功能
- 系统资源监控 (CPU、内存、磁盘、网络)
- 应用健康检查
- 性能分析工具
- 远程诊断接口

---

## 四、项目目录结构

```
TemplateQtHost/
├── CMakeLists.txt                    # 顶层 CMake 配置
├── cmake/                            # CMake 模块
│   ├── FindQt6.cmake
│   └── CompilerWarnings.cmake
├── README.md
├── LICENSE
├── .gitignore
│
├── apps/                             # 应用程序
│   └── main.cpp
│
├── src/                              # 源代码
│   ├── core/                         # 核心模块
│   │   ├── ThreadManager/
│   │   │   ├── ThreadManager.h
│   │   │   ├── ThreadManager.cpp
│   │   │   ├── WorkerThread.h
│   │   │   └── WorkerThread.cpp
│   │   ├── EventBus/
│   │   │   ├── EventBus.h
│   │   │   └── EventBus.cpp
│   │   └── Singleton.h
│   │
│   ├── communication/                # 通讯模块
│   │   ├── AbstractCommunication.h
│   │   ├── SerialCommunication/
│   │   │   ├── SerialCommunication.h
│   │   │   └── SerialCommunication.cpp
│   │   ├── NetworkCommunication/
│   │   │   ├── TcpCommunication.h
│   │   │   ├── TcpCommunication.cpp
│   │   │   ├── UdpCommunication.h
│   │   │   └── UdpCommunication.cpp
│   │   └── CommunicationFactory.h
│   │
│   ├── protocol/                     # 协议模块
│   │   ├── AbstractProtocol.h
│   │   ├── ModbusProtocol/
│   │   ├── SiemensProtocol/
│   │   └── ProtocolFactory.h
│   │
│   ├── data/                         # 数据处理
│   │   ├── DataPipeline.h
│   │   ├── CircularBuffer.h
│   │   ├── DataCache.h
│   │   └── DataProcessor.h
│   │
│   ├── device/                       # 设备管理
│   │   ├── AbstractDevice.h
│   │   ├── DeviceManager.h
│   │   └── DeviceFactory.h
│   │
│   ├── logger/                       # 日志系统
│   │   ├── LogManager.h
│   │   ├── LogManager.cpp
│   │   ├── LogWriter.h
│   │   └── LogRotator.h
│   │
│   ├── config/                       # 配置管理
│   │   ├── ConfigManager.h
│   │   └── ConfigManager.cpp
│   │
│   └── alarm/                        # 报警管理
│       ├── AlarmManager.h
│       └── AlarmItem.h
│
├── ui/                               # 界面模块
│   ├── MainWindow/
│   │   ├── MainWindow.h
│   │   ├── MainWindow.cpp
│   │   └── MainWindow.ui
│   ├── Widgets/                      # 自定义控件
│   │   ├── RealTimeChart/
│   │   ├── DataTableView/
│   │   ├── Instrument/
│   │   └── Indicator/
│   ├── Models/                       # 数据模型
│   │   ├── ChartModel.h
│   │   └── TableModel.h
│   └── Styles/                       # 样式文件
│       └── themes/
│
├── resources/                        # 资源文件
│   ├── icons/
│   ├── images/
│   ├── qss/                          # 样式表
│   └── qrc/
│       └── resources.qrc
│
├── tests/                            # 单元测试
│   ├── CMakeLists.txt
│   ├── test_thread_manager.cpp
│   ├── test_communication.cpp
│   └── test_protocol.cpp
│
├── benchmarks/                       # 性能测试
│   └── benchmark_data_processing.cpp
│
├── plugins/                          # 插件目录
│   ├── CMakeLists.txt
│   └── sample_plugin/
│
├── docs/                             # 文档
│   ├── api/
│   ├── architecture/
│   └── tutorials/
│
└── scripts/                          # 脚本工具
    ├── build.bat
    ├── build.sh
    └── deploy/
```

---

## 五、CMake 配置

### 5.1 顶层 CMakeLists.txt
```cmake
cmake_minimum_required(VERSION 3.20)
project(TemplateQtHost VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS 
    Core 
    Gui 
    Widgets 
    Network 
    SerialBus
    Concurrent
    Charts
    DataVisualization
)

add_subdirectory(src)
add_subdirectory(ui)
add_subdirectory(apps)

enable_testing()
add_subdirectory(tests)
```

### 5.2 编译选项
- 开启所有警告
-  Treat warnings as errors (Release)
- 优化级别：Release (-O2), Debug (-O0 -g)
- 支持 LTO (Link Time Optimization)

---

## 六、关键技术实现策略

### 6.1 多线程架构

#### 线程模型
```
UI Thread (主线程)
    └── 只负责界面渲染和用户交互
    
Worker Thread Pool (工作线程池)
    ├── Communication Thread (通讯线程)
    │   └── 处理所有 IO 操作
    ├── Data Processing Thread (数据处理线程)
    │   └── 数据解析、计算、转换
    ├── Database Thread (数据库线程)
    │   └── 数据持久化
    └── Background Thread (后台线程)
        └── 日志写入、文件操作等
```

#### 线程间通信
- **信号槽**: `Qt::QueuedConnection` 异步通信
- **事件队列**: 自定义事件分发
- **共享内存**: `QSharedMemory` 大数据传递
- **无锁队列**: 高性能数据交换

### 6.2 高性能数据处理

#### 数据流优化
```
设备原始数据 
    → [零拷贝缓冲区] 
    → [协议解析 - 工作线程] 
    → [数据转换 - 工作线程] 
    → [环形缓冲区 - 线程安全] 
    → [UI 更新 - 定时节流]
```

#### 关键技术
1. **内存池**: 预分配内存，避免频繁 new/delete
2. **对象池**: 复用对象，减少构造析构开销
3. **批量更新**: 累积数据后一次性更新 UI
4. **延迟加载**: 按需加载数据

### 6.3 界面防卡顿

#### 更新策略
```cpp
// 数据节流器
class DataThrottler {
    // 限制更新频率 (如 30fps)
    // 累积数据，批量更新
};

// 数据采样器
class DataSampler {
    // LTTB (Largest-Triangle-Three-Buckets) 算法
    // 降采样显示
};
```

#### 渲染优化
- 使用 OpenGL 加速图表渲染
- 双缓冲技术避免闪烁
- 只重绘变化区域

### 6.4 可靠性保障

#### 异常处理
- 所有线程入口函数 try-catch 包裹
- 异常信息通过信号传递到主线程
- 关键操作事务化

#### 看门狗机制
```cpp
class Watchdog {
    // 监控关键线程健康状态
    // 超时自动重启
    // 心跳检测
};
```

#### 断线重连
- 指数退避策略
- 重连次数限制
- 重连失败告警

---

## 七、开发规范

### 7.1 命名规范
- 类名：大驼峰 (PascalCase)
- 函数名：小驼峰 (camelCase)
- 成员变量：m_前缀
- 信号槽：动词开头 (dataReceived, errorOccurred)

### 7.2 注释规范
- Doxygen 风格
- 公共 API 必须注释
- 复杂算法必须注释

### 7.3 代码审查
- 使用 Clang-Tidy
- 使用 Clang-Format 格式化
- CPPLint 检查

### 7.4 版本控制
- Git Flow 工作流
- Conventional Commits 提交规范
- Semantic Versioning 版本号

---

## 八、测试策略

### 8.1 单元测试
- Google Test / Qt Test
- 覆盖率目标：>80%
- CI 自动运行

### 8.2 集成测试
- 模块间接口测试
- 端到端测试

### 8.3 性能测试
- 基准测试 (Benchmark)
- 压力测试
- 内存泄漏检测 (Valgrind/Dr.Memory)

### 8.4 稳定性测试
- 7x24 小时连续运行
- 异常注入测试

---

## 九、部署方案

### 9.1 打包工具
- Windows: CPack / Inno Setup
- Linux: AppImage / Flatpak
- 安装包自动生成

### 9.2 依赖管理
- 静态链接 vs 动态链接
- 依赖库版本锁定
- 离线安装包

### 9.3 自动更新
- 版本检测
- 增量更新
- 断点续传

---

## 十、实施计划

### 阶段一：基础框架搭建 (2 周)
- [ ] 项目初始化 (CMake + Qt6)
- [ ] 目录结构创建
- [ ] 线程池管理实现
- [ ] 日志系统实现
- [ ] 配置管理实现

### 阶段二：通讯框架开发 (3 周)
- [ ] 通讯基类抽象
- [ ] 串口通讯实现
- [ ] 网络通讯实现
- [ ] 通讯管理器
- [ ] 单元测试

### 阶段三：协议框架开发 (2 周)
- [ ] 协议抽象层
- [ ] Modbus 协议实现
- [ ] 协议工厂
- [ ] 自定义协议示例

### 阶段四：数据处理引擎 (2 周)
- [ ] 数据管道
- [ ] 环形缓冲区
- [ ] 数据缓存
- [ ] 性能优化

### 阶段五：UI 框架开发 (3 周)
- [ ] 主窗口架构
- [ ] 实时曲线控件
- [ ] 数据表格
- [ ] 自定义控件库
- [ ] 样式系统

### 阶段六：设备管理模块 (2 周)
- [ ] 设备抽象类
- [ ] 设备管理器
- [ ] 设备模板
- [ ] 设备发现机制

### 阶段七：辅助模块开发 (2 周)
- [ ] 报警管理
- [ ] 事件总线
- [ ] 数据持久化
- [ ] 用户权限

### 阶段八：集成测试与优化 (2 周)
- [ ] 集成测试
- [ ] 性能优化
- [ ] 稳定性测试
- [ ] 文档完善

**总计**: 约 18 周 (4.5 个月)

---

## 十一、扩展方向

### 11.1 插件系统
- 插件 SDK
- 插件市场
- 热插拔支持

### 11.2 云端集成
- MQTT 协议
- OPC UA
- RESTful API
- WebSocket

### 11.3 人工智能
- 异常检测
- 预测性维护
- 数据可视化增强

### 11.4 数字孪生
- 3D 可视化
- 实时仿真
- VR/AR 接口

---

## 十二、风险与应对

### 技术风险
1. **Qt6 兼容性问题**: 提前验证所有依赖模块
2. **性能瓶颈**: 早期进行性能测试，预留优化空间
3. **跨平台问题**: 持续集成多平台测试

### 管理风险
1. **需求变更**: 敏捷开发，快速迭代
2. **人员流动**: 完善文档，知识共享
3. **进度延期**: 预留缓冲时间，优先级管理

---

## 十三、总结

本框架设计遵循工业级软件的高标准，具备以下核心优势:

✅ **高性能**: 多线程架构 + 零拷贝 + 异步 IO  
✅ **高可靠**: 看门狗 + 异常处理 + 断线重连  
✅ **易扩展**: 插件化 + 模块化 + 接口抽象  
✅ **易维护**: 分层清晰 + 文档完善 + 测试覆盖  
✅ **易用性**: 配置化 + 可视化 + 脚本支持  

通过本框架，开发者可以快速构建专业的工业上位机应用，将精力集中在业务逻辑而非基础设施上。
