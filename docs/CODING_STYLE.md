# Qt6 Industrial Framework - Coding Style Guide

## 1. 命名规范

### 1.1 类名
- 使用大驼峰命名法 (PascalCase)
- 示例：`ThreadManager`, `AbstractCommunication`

### 1.2 函数名
- 使用小驼峰命名法 (camelCase)
- 示例：`postTask`, `getConnectionInfo`

### 1.3 变量名
- 成员变量使用 `m_` 前缀
- 局部变量使用小写字母开头
- 示例：`m_threadCount`, `taskQueue`

### 1.4 信号槽
- 使用动词开头，过去式命名
- 示例：`dataReceived`, `connectionStatusChanged`

## 2. 文件组织

### 2.1 头文件
- 使用 `#pragma once` 防止重复包含
- 按以下顺序包含头文件：
  1. 对应的头文件
  2. Qt 系统头文件
  3. 标准库头文件
  4. 项目内部头文件

### 2.2 源文件
- 实现文件只包含必要的头文件
- 使用前置声明减少依赖

## 3. 代码格式

### 3.1 缩进
- 使用 4 个空格
- 不使用 Tab

### 3.2 括号
- 函数定义的括号另起一行
- 控制语句的括号在同一行

```cpp
void function()
{
    if (condition) {
        // code
    }
}
```

### 3.3 空行
- 函数之间空一行
- 逻辑块之间空一行

## 4. 注释规范

### 4.1 Doxygen 风格
```cpp
/**
 * @brief 函数简要描述
 * @param param1 参数描述
 * @return 返回值描述
 */
int function(int param1);
```

### 4.2 类注释
```cpp
/**
 * @class ClassName
 * @brief 类的简要描述
 * 
 * 详细描述...
 */
```

## 5. Qt 特定规范

### 5.1 信号槽
- 使用新语法连接信号槽
- 使用 `connect` 返回值检查连接是否成功

### 5.2 内存管理
- 使用 Qt 的父子对象机制
- 使用智能指针管理资源
- 避免内存泄漏

### 5.3 字符串
- 使用 `QString` 而不是 `std::string`
- 使用 `qPrintable()` 打印 QString

## 6. 错误处理

### 6.1 异常
- 不主动抛出异常
- 捕获并记录异常信息

### 6.2 返回值
- 使用布尔值表示成功/失败
- 提供详细的错误信息

## 7. 性能优化

### 7.1 容器
- 使用 `reserve()` 预分配空间
- 使用 `const reference` 传递容器

### 7.2 字符串
- 使用 `QStringBuilder` 连接字符串
- 避免频繁的字符串拼接

### 7.3 线程
- 使用线程池而不是创建新线程
- 使用原子操作减少锁的使用

## 8. 提交规范

### 8.1 Commit Message
```
<type>(<scope>): <subject>

<body>

<footer>
```

### 8.2 Type
- feat: 新功能
- fix: 修复 bug
- docs: 文档更新
- style: 代码格式
- refactor: 重构
- test: 测试
- chore: 构建/工具

### 8.3 示例
```
feat(logger): add async logging support

- Implement async log writer thread
- Add log queue with configurable size
- Improve log performance by 50%

Closes #123
```
