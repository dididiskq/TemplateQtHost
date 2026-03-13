# Bug 修复总结 (最终版)

## 已修复的问题

### 7. 日志递归调用导致界面卡死问题 ✅

#### 问题描述
启动 apps 时界面卡住，日志文件迅速增长到几个 G

**修复**：添加递归调用保护，移除危险的 qDebug() 调用

### 8. qDebug() 内容写入日志文件问题 ✅

#### 问题描述
启动应用后，日志文件中记录了大量的 Qt Debug 和 Info 消息，导致日志文件快速增长

#### 根本原因
Qt 的消息处理器 `qtMessageHandler` 拦截了所有的 Qt 消息（包括 `qDebug()`, `qInfo()`），并将它们全部写入日志文件。Qt 框架本身会产生很多调试信息，这些信息不应该全部写入日志文件。

#### 修复方案

**分离 qDebug() 和日志记录**：
```cpp
void qtMessageHandler(QtMsgType type, const QMessageLogContext& context, const QString& msg)
{
    LogLevel level = LogLevel::Info;
    switch (type)
    {
        case QtDebugMsg:  level = LogLevel::Debug; break;
        case QtInfoMsg:   level = LogLevel::Info; break;
        case QtWarningMsg: level = LogLevel::Warning; break;
        case QtCriticalMsg: level = LogLevel::Error; break;
        case QtFatalMsg:  level = LogLevel::Fatal; break;
    }

    // 只记录 Warning 及以上级别的消息到日志文件
    if (level >= LogLevel::Warning)
    {
        g_inLogHandler = true;
        g_logDepth++;
        
        QString formattedMsg = QString("[%1] %2").arg(context.category).arg(msg);
        g_logManager->log(level, formattedMsg, "Qt");
        
        g_logDepth--;
        g_inLogHandler = false;
    }
    else
    {
        // Debug 和 Info 级别的消息直接输出到控制台
        fprintf(stdout, "%s %s: %s\n", 
                qPrintable(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz")),
                LogManager::levelToString(level),
                qPrintable(msg));
    }
}
```

#### 修复要点
1. **日志级别分离**：
   - **Debug/Info**：只输出到控制台，不写入日志文件
   - **Warning/Error/Fatal**：既输出到控制台，也写入日志文件

2. **控制台输出**：使用 `fprintf(stdout)` 直接输出到控制台

3. **日志文件**：只记录重要的警告和错误信息

#### 效果对比

**修复前**：
```
日志文件内容（快速增长到几个 G）：
2026-03-13 13:24:01.313 INFO [Qt mainThread:22960] ...
2026-03-13 13:24:01.174 INFO [Qt mainThread:22960] ...
2026-03-13 13:24:01.040 INFO [Qt mainThread:22960] ...
...（海量 Qt 框架调试信息）
```

**修复后**：
```
控制台输出：
2026-03-13 13:24:01.313 DEBUG: Some debug message
2026-03-13 13:24:01.174 INFO: Some info message

日志文件内容（只包含重要信息）：
2026-03-13 13:24:00.520 WARN  [Qt] Network error occurred
2026-03-13 13:24:00.393 ERROR [Qt] Failed to connect to database
```

### 关键知识点

**Qt 日志级别分类**：
- **qDebug()** → Debug 级别 → 只输出到控制台
- **qInfo()** → Info 级别 → 只输出到控制台
- **qWarning()** → Warning 级别 → 控制台 + 日志文件
- **qCritical()** → Error 级别 → 控制台 + 日志文件
- **qFatal()** → Fatal 级别 → 控制台 + 日志文件

**最佳实践**：
```cpp
// 应用程序代码
qDebug() << "Debug info";      // 只在控制台显示
qInfo() << "Normal info";      // 只在控制台显示
qWarning() << "Warning msg";   // 控制台 + 日志文件
qCritical() << "Error msg";    // 控制台 + 日志文件

// 使用 LogManager
logger->debug("Debug info");   // 写入日志文件（如果级别允许）
logger->info("Normal info");   // 写入日志文件
logger->warning("Warning");    // 写入日志文件
logger->error("Error");        // 写入日志文件
```

## 总结

通过这一系列修复，解决了：
1. ✅ CMake 找不到源文件的问题
2. ✅ AutoMoc 编译失败的问题
3. ✅ 模板类使用 Q_OBJECT 的错误
4. ✅ QAtomicInteger 类型不匹配的错误
5. ✅ 函数签名不匹配的错误
6. ✅ const_cast 使用错误
7. ✅ 线程 ID 类型转换错误
8. ✅ 返回类型声明错误
9. ✅ connect 信号槽参数不匹配的错误
10. ✅ ConfigManager get() 函数调用歧义
11. ✅ ThreadManager postTask() 返回值错误
12. ✅ 日志轮转无限循环问题
13. ✅ 日志文件路径问题
14. ✅ 日志递归调用导致界面卡死的问题
15. ✅ **qDebug() 内容写入日志文件的问题**

现在项目实现了：
- ✅ **qDebug()/qInfo()**：只输出到控制台，不写入日志文件
- ✅ **qWarning()/qCritical()/qFatal()**：既输出到控制台，也写入日志文件
- ✅ **LogManager 日志**：根据配置的级别写入日志文件
- ✅ **日志文件不再快速增长**：只记录重要的警告和错误信息

🎉
