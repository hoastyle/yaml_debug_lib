# YAML Debug Library

[![Version](https://img.shields.io/badge/version-1.0.0-blue.svg)](https://github.com/yaml-debug/yaml-debug-lib)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-blue.svg)](https://en.wikipedia.org/wiki/C%2B%2B17)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![Build Status](https://img.shields.io/badge/build-passing-brightgreen.svg)](#building)

**一个零侵入的框架级YAML-CPP调试和验证库**，用最小的代码改动发现所有YAML配置访问问题并精确定位源码位置。

## ✨ 核心特性

🚀 **零侵入集成** - 只需添加一个宏定义，无需修改任何业务代码
🔍 **全局问题收集** - 一次运行发现所有配置访问异常
📍 **精确位置定位** - 自动记录文件名和行号
🛡️ **配置模式验证** - 预定义配置结构，确保完整性
⚡ **性能友好** - 可完全禁用，不影响生产环境
🎯 **灵活控制** - 支持函数级、代码块级、条件监控

## 🎯 解决的问题

在大型项目中，当配置文件结构发生变更时，往往难以快速定位所有受影响的代码位置：

- ❌ **传统方式**: 需要在每个配置访问点都添加异常检查代码
- ❌ **手工排查**: 容易遗漏，只能发现第一个错误就停止
- ❌ **运行时发现**: 问题可能在生产环境才暴露

- ✅ **YAML Debug Library**: 框架级自动收集所有问题，精确定位，一次性解决

## 🚀 快速开始

### 方案一：最小化集成（推荐）

```cpp
// 1. 添加一个宏定义
#define YAML_GLOBAL_DEBUG_MODE
#include "yaml_integration.h"

// 2. 原有代码完全不变！
int main() {
    auto config = YAML::LoadFile("config.yaml");  // 自动使用调试版本
    std::string host = config["database"]["host"].as<std::string>();
    // 程序退出时自动显示所有配置问题
    return 0;
}
```

### 方案二：选择性集成

```cpp
#include "yaml_integration.h"

int main() {
    YAML_START_SESSION("My App Config Debug");

    auto config = YAML_LOAD_FILE_DEBUG("config.yaml");
    std::string host = config["database"]["host"].as<std::string>();

    YAML_END_SESSION(); // 自动显示报告
    return 0;
}
```

### 方案三：配置管理器集成

```cpp
#include "yaml_integration.h"

int main() {
    auto config_mgr = create_config_manager<true>("config.yaml", "App Config");

    config_mgr.validate_web_config();  // 预验证

    auto& config = config_mgr.get();
    std::string host = config["database"]["host"].as<std::string>();

    if (config_mgr.has_issues()) {
        config_mgr.print_report();
        return 1;
    }

    return 0;
}
```

## 📊 输出示例

```
🔍 YAML配置访问问题报告 (3个问题):
================================================================================

📂 未定义节点 (2个):

  问题 1:
    📍 位置: main.cpp:42
    🔑 路径: database.user
    💬 详情: 访问了不存在的配置节点: user
    ⏰ 时间: 2024-01-01 12:00:00

  问题 2:
    📍 位置: config_manager.cpp:156
    🔑 路径: database.connection.timeout
    💬 详情: 访问了不存在的配置节点: connection
    ⏰ 时间: 2024-01-01 12:00:01

📂 转换失败 (1个):

  问题 3:
    📍 位置: database.cpp:89
    🔑 路径: database.host
    💬 详情: 类型转换失败: bad conversion
    🎯 期望: int, 实际: Scalar
    ⏰ 时间: 2024-01-01 12:00:02

================================================================================
💡 提示: 修复这些问题可以避免运行时异常和配置错误
```

## 🛠️ 安装和构建

### 🚀 快速开始 (推荐)

使用自动化脚本，一键完成所有操作：

```bash
# 1. 构建项目
./scripts/build.sh

# 2. 运行测试和示例
./scripts/test.sh

# 3. 安装到系统 (可选)
sudo ./scripts/install.sh

# 4. 集成到现有项目
./scripts/integrate.sh /path/to/your/project
```

### 📋 脚本说明

#### 🔨 构建脚本 (`scripts/build.sh`)
```bash
# 基本构建
./scripts/build.sh

# 调试构建，包含示例和测试
./scripts/build.sh Debug ON ON OFF

# 发布构建，启用栈跟踪支持
./scripts/build.sh Release OFF OFF ON

# 查看帮助
./scripts/build.sh --help
```

**参数说明：**
- `BUILD_TYPE`: Debug|Release|RelWithDebInfo|MinSizeRel
- `BUILD_EXAMPLES`: ON|OFF (构建示例程序)
- `BUILD_TESTS`: ON|OFF (构建测试程序)  
- `ENABLE_STACKTRACE`: ON|OFF (启用栈跟踪支持)

#### 🧪 测试脚本 (`scripts/test.sh`)
```bash
# 运行所有测试
./scripts/test.sh

# 仅运行示例程序
./scripts/test.sh --type examples

# 详细模式并生成报告
./scripts/test.sh --verbose --report

# 测试后清理临时文件
./scripts/test.sh --cleanup

# 查看帮助
./scripts/test.sh --help
```

#### 📦 安装脚本 (`scripts/install.sh`)
```bash
# 系统安装 (需要sudo)
sudo ./scripts/install.sh

# 用户安装 (安装到 ~/.local)
./scripts/install.sh --user

# 自定义安装路径
./scripts/install.sh --prefix /opt/yaml_debug

# 强制重新安装
sudo ./scripts/install.sh --force

# 查看帮助
./scripts/install.sh --help
```

#### 🔗 集成脚本 (`scripts/integrate.sh`)
```bash
# 子模块集成 (推荐)
./scripts/integrate.sh /path/to/your/project

# 源码复制集成
./scripts/integrate.sh --mode copy ~/my_project

# CMake FetchContent集成
./scripts/integrate.sh --mode fetch ~/my_project

# 不创建示例代码
./scripts/integrate.sh --no-example ~/my_project

# 查看帮助
./scripts/integrate.sh --help
```

**集成模式说明：**
- `submodule`: 使用git submodule添加依赖
- `copy`: 直接复制源码到项目目录
- `fetch`: 使用CMake FetchContent自动获取

### 🛠️ 手动安装方式

#### 方式一：使用CMake FetchContent

```cmake
include(FetchContent)

FetchContent_Declare(
    yaml_debug
    GIT_REPOSITORY https://github.com/your-org/yaml-debug-lib.git
    GIT_TAG main
)
FetchContent_MakeAvailable(yaml_debug)

target_link_libraries(your_target PRIVATE yaml_debug::yaml_debug)
```

#### 方式二：作为子项目

```bash
cd your_project
git submodule add https://github.com/your-org/yaml-debug-lib.git third_party/yaml_debug
```

```cmake
# CMakeLists.txt
add_subdirectory(third_party/yaml_debug)
target_link_libraries(your_target PRIVATE yaml_debug::yaml_debug)
```

#### 方式三：手动构建和安装

```bash
git clone https://github.com/your-org/yaml-debug-lib.git
cd yaml-debug-lib
mkdir build && cd build
cmake .. -DYAML_DEBUG_BUILD_EXAMPLES=ON
make
sudo make install
```

然后在你的项目中：

```cmake
find_package(yaml_debug REQUIRED)
target_link_libraries(your_target PRIVATE yaml_debug::yaml_debug)
```

## 📚 使用指南

### 基本监控模式

```cpp
// 启动监控
YAML_START_MONITORING(false);  // 不启用详细模式

// 业务代码
load_config();
setup_database();

// 停止监控并显示报告
YAML_STOP_MONITORING(true);   // 显示完整报告
```

### 函数级监控

```cpp
void load_database_config() {
    YAML_FUNCTION_DEBUG("load_database_config");

    auto config = YAML_LOAD_FILE_DEBUG("db.yaml");
    // 函数结束时自动报告问题
}
```

### 代码块级监控

```cpp
YAML_BLOCK_DEBUG_BEGIN("Database Setup");

auto config = YAML_LOAD_FILE_DEBUG("config.yaml");
setup_database_connection(config);

YAML_BLOCK_DEBUG_END();  // 自动显示该代码块的问题
```

### 条件监控

```cpp
bool debug_mode = get_debug_flag();
YAML_DEBUG_IF(debug_mode, {
    auto config = YAML_LOAD_FILE_DEBUG("config.yaml");
    YAML_SCAN_CONFIG(config);
});
```

### 配置模式验证

```cpp
// 定义配置模式
YamlDebug::SchemaBuilder schema;
schema.require("database.host", YAML::NodeType::Scalar, "数据库地址")
      .require("database.port", YAML::NodeType::Scalar, "数据库端口")
      .range("database.port", 1, 65535)
      .optional("database.ssl", YAML::NodeType::Scalar, "SSL设置")
      .allow_values("database.ssl", {"disable", "prefer", "require"});

// 验证配置
auto config = YAML_LOAD_FILE_DEBUG("config.yaml");
bool is_valid = YamlDebug::ConfigScanner::validate_schema(config["database"], schema);
```

### 自定义验证器

```cpp
schema.require("email", YAML::NodeType::Scalar, "邮箱地址")
      .validate("email", [](const YamlDebug::DebugNode& node) -> bool {
          std::string email = node.as<std::string>();
          return email.find("@") != std::string::npos &&
                 email.find(".") != std::string::npos;
      });
```

## 🎛️ 配置选项

### CMake 构建选项

| 选项 | 默认值 | 说明 |
|------|--------|------|
| `YAML_DEBUG_BUILD_EXAMPLES` | `ON` | 构建示例程序 |
| `YAML_DEBUG_BUILD_TESTS` | `OFF` | 构建测试程序 |
| `YAML_DEBUG_INSTALL` | `ON` | 安装库文件 |
| `YAML_DEBUG_ENABLE_STACKTRACE` | `OFF` | 启用栈跟踪支持 |

### 编译时宏定义

| 宏 | 说明 |
|----|------|
| `YAML_GLOBAL_DEBUG_MODE` | 启用全局调试模式，自动替换YAML::Node |
| `YAML_DEBUG_BUILD` | 调试构建模式 |
| `YAML_RELEASE_BUILD` | 发布构建模式，自动禁用调试 |

### 运行时控制

```cpp
// 启用/禁用调试
YAML_ENABLE_DEBUG();
YAML_DISABLE_DEBUG();

// 清空问题记录
YAML_CLEAR_DEBUG();

// 打印报告
YAML_PRINT_REPORT();
YAML_PRINT_SUMMARY();
```

## 🏗️ 架构设计

### 核心组件

```
yaml_debug_lib/
├── include/
│   ├── yaml_debug.h        # 核心调试节点和异常收集器
│   ├── yaml_scanner.h      # 配置扫描和验证工具
│   └── yaml_integration.h  # 集成接口和便捷宏
├── examples/               # 使用示例
├── cmake/                  # CMake配置文件
└── CMakeLists.txt         # 构建配置
```

### 设计模式

- **代理模式**: `DebugNode`透明代理`YAML::Node`的所有操作
- **单例模式**: `GlobalIssueCollector`全局收集问题信息
- **RAII模式**: `DebugSession`自动管理调试会话生命周期
- **构建器模式**: `SchemaBuilder`构建配置验证规则

### 关键类

```cpp
namespace YamlDebug {
    class DebugNode;              // YAML节点调试包装器
    class GlobalIssueCollector;   // 全局异常收集器
    class ConfigScanner;          // 配置扫描器
    class SchemaBuilder;          // 配置模式构建器
    class DebugSession;           // 调试会话管理器
}
```

## 🔧 高级特性

### 性能监控

```cpp
YAML_START_PERFORMANCE_MONITOR();

// 执行配置访问操作
for (int i = 0; i < 1000; ++i) {
    process_config(config);
    YamlDebug::PerformanceMonitor::record_access();
}

YAML_STOP_PERFORMANCE_MONITOR();  // 显示性能报告
```

### 配置复杂度分析

```cpp
auto config = YAML_LOAD_FILE_DEBUG("complex_config.yaml");
YAML_ANALYZE_COMPLEXITY(config);
```

输出示例：
```
📊 配置复杂度分析:
  📄 总节点数: 156
  📁 映射节点: 43
  📋 序列节点: 28
  📝 标量节点: 85
  🔢 最大深度: 8
  🔀 最大分支: 12
  💯 复杂度评分: 67/100 (复杂)
```

### 配置对比分析

```cpp
// 查找未使用的配置项
std::set<std::string> used_paths = {
    "database.host", "database.port", "server.listen"
};

YamlDebug::ConfigScanner::find_unused_configs(config, used_paths);
```

### 环境相关调试

```cpp
// 只在开发环境启用调试
#ifdef DEBUG
    #define YAML_GLOBAL_DEBUG_MODE
#endif

// 或者运行时控制
std::string env = std::getenv("ENVIRONMENT");
YAML_DEBUG_IF(env == "development" || env == "testing", {
    // 调试代码
});
```

## 🔍 故障排除

### 常见问题

**Q: 编译错误：找不到yaml-cpp**
```bash
# 确保已安装yaml-cpp
sudo apt-get install libyaml-cpp-dev  # Ubuntu/Debian
brew install yaml-cpp                  # macOS
```

**Q: 链接错误：undefined reference**
```cmake
# 确保正确链接
target_link_libraries(your_target PRIVATE yaml_debug::yaml_debug)
```

**Q: 运行时没有调试输出**
```cpp
// 检查是否启用了调试
YAML_ENABLE_DEBUG();

// 或者检查是否定义了正确的宏
#define YAML_GLOBAL_DEBUG_MODE
```

**Q: 性能影响**
```cpp
// 生产环境可以完全禁用
#ifdef PRODUCTION
    YAML_DISABLE_DEBUG();
#endif

// 或者使用发布构建
cmake .. -DCMAKE_BUILD_TYPE=Release
```

### 调试技巧

1. **使用详细模式**查看实时问题：
```cpp
YAML_START_MONITORING(true);  // 启用详细模式
```

2. **分段调试**定位具体问题：
```cpp
YAML_BLOCK_DEBUG_BEGIN("Config Loading");
// 配置加载代码
YAML_BLOCK_DEBUG_END();

YAML_BLOCK_DEBUG_BEGIN("Database Setup");
// 数据库设置代码
YAML_BLOCK_DEBUG_END();
```

3. **使用配置扫描**了解结构：
```cpp
YAML_SCAN_CONFIG(config);
```

## 🤝 贡献指南

我们欢迎各种形式的贡献！

### 开发环境设置

```bash
git clone https://github.com/your-org/yaml-debug-lib.git
cd yaml-debug-lib
mkdir build && cd build
cmake .. -DYAML_DEBUG_BUILD_EXAMPLES=ON -DYAML_DEBUG_BUILD_TESTS=ON
make
```

### 代码风格

- 使用 clang-format 格式化代码
- 遵循 Google C++ Style Guide
- 提供充分的测试覆盖

```bash
# 格式化代码
make yaml_debug_format

# 运行测试
make test
```

### 提交规范

- 提交信息使用英文
- 遵循 [Conventional Commits](https://www.conventionalcommits.org/) 规范
- 每个PR包含单一功能或修复

## 📄 许可证

本项目使用 [MIT 许可证](LICENSE)。

## 🙏 致谢

- [yaml-cpp](https://github.com/jbeder/yaml-cpp) - 优秀的YAML C++库
- 所有贡献者和用户的支持

## 📞 联系方式

- 问题报告：[GitHub Issues](https://github.com/your-org/yaml-debug-lib/issues)
- 功能请求：[GitHub Discussions](https://github.com/your-org/yaml-debug-lib/discussions)
- 邮件：yaml-debug@example.com

---

**让YAML配置调试变得简单高效！** 🎉