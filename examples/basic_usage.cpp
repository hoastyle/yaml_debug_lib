/**
 * @file basic_usage.cpp
 * @brief YAML Debug Library 基本用法示例
 *
 * 演示如何使用yaml-debug库进行基本的配置调试
 * 展示最小化改动的集成方案
 */

#include <iostream>
#include <string>
#include <fstream>

// 方案1: 最小化集成 - 只需定义一个宏
#ifndef YAML_GLOBAL_DEBUG_MODE
#define YAML_GLOBAL_DEBUG_MODE
#endif
#include "../include/yaml_integration.h"

// 测试配置类 - 模拟现有项目中的配置处理逻辑
class DatabaseConfig {
private:
  std::string host_;
  int port_;
  std::string database_;
  std::string username_;

public:
  // 原有的配置加载代码 - 完全无需修改！
  void load_from_yaml(const std::string &config_file) {
    std::cout << "📁 加载数据库配置..." << std::endl;

    // 使用调试版本的LoadFile函数
    auto config = YamlDebug::LoadFile(config_file);

    // 正常的配置访问 - 框架会自动记录所有问题
    host_ = config["database"]["host"].as<std::string>();
    port_ = config["database"]["port"].as<int>();
    database_ = config["database"]["name"].as<std::string>();
    username_ =
        config["database"]["user"].as<std::string>(); // 这个键不存在，会被记录

    // 访问不存在的嵌套配置
    auto timeout = config["database"]["connection"]["timeout"].as<int>(30);
    (void)timeout; // 避免未使用变量警告

    // 尝试错误的类型转换
    try {
      auto invalid_port = config["database"]["host"].as<int>(); // 类型错误
      (void)invalid_port; // 避免未使用变量警告
    } catch (const std::exception &e) {
      std::cout << "捕获到预期的类型转换异常" << std::endl;
    }

    std::cout << "✅ 配置加载完成" << std::endl;
    std::cout << "   Host: " << host_ << std::endl;
    std::cout << "   Port: " << port_ << std::endl;
    std::cout << "   Database: " << database_ << std::endl;
  }

  void print_config() const {
    std::cout << "\n📋 当前数据库配置:" << std::endl;
    std::cout << "  Host: " << host_ << std::endl;
    std::cout << "  Port: " << port_ << std::endl;
    std::cout << "  Database: " << database_ << std::endl;
    std::cout << "  Username: " << username_ << std::endl;
  }
};

// 创建测试配置文件的函数
void create_test_config() {
  std::cout << "🔧 创建测试配置文件..." << std::endl;

  const char *config_content = R"yaml(
# 测试配置文件
database:
  host: "localhost"
  port: 3306
  name: "test_db"
  # 注意：这里故意缺少 'user' 字段来测试错误检测

server:
  listen: "0.0.0.0"
  port: "8080"  # 注意：这是字符串，可能导致类型问题

logging:
  level: "info"
  file: "/var/log/app.log"
)yaml";

  std::ofstream file("test_config.yaml");
  file << config_content;
  file.close();

  std::cout << "✅ 测试配置文件创建完成" << std::endl;
}

int main() {
  std::cout << "🚀 YAML Debug Library - 基本用法示例" << std::endl;
  std::cout << std::string(50, '=') << std::endl;

  // 创建测试配置文件
  create_test_config();

  // 创建数据库配置对象
  DatabaseConfig db_config;

  try {
    // 加载配置 - 这个过程中会自动记录所有访问问题
    db_config.load_from_yaml("test_config.yaml");

    // 打印加载的配置
    db_config.print_config();

  } catch (const std::exception &e) {
    std::cerr << "❌ 配置加载失败: " << e.what() << std::endl;
  }

  std::cout << "\n" << std::string(50, '=') << std::endl;
  std::cout << "🏁 示例程序完成" << std::endl;

  // 注意：由于使用了YAML_GLOBAL_DEBUG_MODE，程序退出时会自动显示
  // 所有收集到的YAML访问问题报告，无需手动调用任何函数！

  return 0;
}

/*
预期输出示例:

🔧 YAML全局调试模式已启用
🚀 启动 Auto Debug Session
==========================================
🔧 创建测试配置文件...
✅ 测试配置文件创建完成
📁 加载数据库配置...
⚠️  [YAML-DEBUG] 2024-01-01 12:00:00 | undefined | database.user |
访问了不存在的配置节点: user
⚠️  [YAML-DEBUG] 2024-01-01 12:00:01 | undefined | database.connection.timeout
| 访问了不存在的配置节点: connection ⚠️  [YAML-DEBUG] 2024-01-01 12:00:02 |
conversion_failed | database.host | 类型转换失败: bad conversion
捕获到预期的类型转换异常
✅ 配置加载完成
   Host: localhost
   Port: 3306
   Database: test_db

📋 当前数据库配置:
  Host: localhost
  Port: 3306
  Database: test_db
  Username:

==========================================
🏁 示例程序完成
🏁 结束 Auto Debug Session

==================================================
📋 Auto Debug Session 问题报告:
==================================================

🔍 YAML配置访问问题报告 (3个问题):
================================================================================

📂 未定义节点 (2个):

  问题 1:
    📍 位置: basic_usage.cpp:42
    🔑 路径: database.user
    💬 详情: 访问了不存在的配置节点: user
    ⏰ 时间: 2024-01-01 12:00:00

  问题 2:
    📍 位置: basic_usage.cpp:45
    🔑 路径: database.connection.timeout
    💬 详情: 访问了不存在的配置节点: connection
    ⏰ 时间: 2024-01-01 12:00:01

📂 转换失败 (1个):

  问题 3:
    📍 位置: basic_usage.cpp:49
    🔑 路径: database.host
    💬 详情: 类型转换失败: bad conversion
    🎯 期望: int, 实际: Scalar
    ⏰ 时间: 2024-01-01 12:00:02

================================================================================
💡 提示: 修复这些问题可以避免运行时异常和配置错误
*/