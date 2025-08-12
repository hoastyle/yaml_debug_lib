/**
 * @file schema_validation.cpp
 * @brief YAML Debug Library 配置模式验证示例
 *
 * 演示如何使用配置模式验证功能来确保配置的完整性和正确性
 * 适用于需要严格配置验证的生产环境
 */

#include <fstream>
#include <iostream>
#include <string>

#include "../include/yaml_integration.h"

// 创建不同场景的测试配置文件
void create_test_configs() {
  std::cout << "🔧 创建测试配置文件..." << std::endl;

  // 完整正确的配置
  const char *valid_config = R"yaml(
# 完整正确的配置文件
database:
  host: "localhost"
  port: 5432
  username: "admin"
  password: "secret123"
  ssl: "prefer"

server:
  listen: "0.0.0.0"
  port: 8080
  workers: 4
  timeout: 30

logging:
  level: "info"
  file: "/var/log/app.log"
  max_size: "100MB"
  max_files: 5

cache:
  type: "redis"
  host: "cache.example.com"
  port: 6379

features:
  authentication: true
  rate_limiting: true
  metrics: true
)yaml";

  // 有问题的配置
  const char *invalid_config = R"yaml(
# 有各种问题的配置文件
database:
  host: "localhost"
  port: "invalid_port"  # 类型错误：应该是数字
  # 缺少必需的 username 字段
  ssl: "invalid_ssl"    # 值不在允许范围内

server:
  listen: "0.0.0.0"
  port: 99999          # 端口号超出范围
  workers: -1          # 负数值
  timeout: 5000        # 超出合理范围

logging:
  level: "verbose"     # 无效的日志级别
  # 缺少必需的 file 字段
  max_files: 200       # 超出范围

# 完全缺少 cache 配置段
# 完全缺少 features 配置段
)yaml";

  // 部分配置（使用默认值）
  const char *partial_config = R"yaml(
# 部分配置，其他使用默认值
database:
  host: "localhost"
  port: 5432
  username: "user"
  # password 将使用默认值

server:
  listen: "127.0.0.1"
  port: 3000
  # workers 和 timeout 将使用默认值

logging:
  level: "debug"
  file: "/tmp/app.log"
  # 其他日志选项将使用默认值
)yaml";

  std::ofstream("valid_config.yaml") << valid_config;
  std::ofstream("invalid_config.yaml") << invalid_config;
  std::ofstream("partial_config.yaml") << partial_config;

  std::cout << "✅ 测试配置文件创建完成" << std::endl;
}

// 定义数据库配置模式
YamlDebug::SchemaBuilder create_database_schema() {
  YamlDebug::SchemaBuilder builder;

  return builder.require("host", YAML::NodeType::Scalar, "数据库主机地址")
      .require("port", YAML::NodeType::Scalar, "数据库端口")
      .range("port", 1, 65535)
      .require("username", YAML::NodeType::Scalar, "数据库用户名")
      .optional("password", YAML::NodeType::Scalar, "数据库密码")
      .optional("ssl", YAML::NodeType::Scalar, "SSL连接模式")
      .allow_values("ssl", {"disable", "prefer", "require"});
}

// 定义服务器配置模式
YamlDebug::SchemaBuilder create_server_schema() {
  YamlDebug::SchemaBuilder builder;

  return builder.require("listen", YAML::NodeType::Scalar, "监听地址")
      .require("port", YAML::NodeType::Scalar, "监听端口")
      .range("port", 1, 65535)
      .optional("workers", YAML::NodeType::Scalar, "工作进程数")
      .range("workers", 1, 64)
      .optional("timeout", YAML::NodeType::Scalar, "请求超时时间(秒)")
      .range("timeout", 1, 300);
}

// 定义日志配置模式
YamlDebug::SchemaBuilder create_logging_schema() {
  YamlDebug::SchemaBuilder builder;

  return builder.require("level", YAML::NodeType::Scalar, "日志级别")
      .allow_values("level", {"debug", "info", "warn", "error", "fatal"})
      .require("file", YAML::NodeType::Scalar, "日志文件路径")
      .optional("max_size", YAML::NodeType::Scalar, "日志文件最大大小")
      .optional("max_files", YAML::NodeType::Scalar, "最大日志文件数量")
      .range("max_files", 1, 50);
}

// 定义缓存配置模式
YamlDebug::SchemaBuilder create_cache_schema() {
  YamlDebug::SchemaBuilder builder;

  return builder.require("type", YAML::NodeType::Scalar, "缓存类型")
      .allow_values("type", {"memory", "redis", "memcached"})
      .optional("host", YAML::NodeType::Scalar, "缓存服务器地址")
      .optional("port", YAML::NodeType::Scalar, "缓存服务器端口")
      .range("port", 1, 65535);
}

// 定义功能开关配置模式
YamlDebug::SchemaBuilder create_features_schema() {
  YamlDebug::SchemaBuilder builder;

  return builder
      .optional("authentication", YAML::NodeType::Scalar, "启用身份验证")
      .optional("rate_limiting", YAML::NodeType::Scalar, "启用速率限制")
      .optional("metrics", YAML::NodeType::Scalar, "启用指标收集");
}

// 验证单个配置段
bool validate_config_section(const YamlDebug::DebugNode &config,
                             const std::string &section_name,
                             const YamlDebug::SchemaBuilder &schema) {
  std::cout << "🔍 验证 " << section_name << " 配置..." << std::endl;

  if (!config[section_name].IsDefined()) {
    std::cout << "⚠️  " << section_name << " 配置段不存在" << std::endl;
    return false;
  }

  // 确保传递给 validate_schema 的是正确的节点
  auto section_node = config[section_name];
  if (!section_node.IsDefined() || !section_node.IsMap()) {
    std::cout << "❌ " << section_name << " 配置段格式错误" << std::endl;
    return false;
  }

  bool is_valid =
      YamlDebug::ConfigScanner::validate_schema(section_node, schema);

  if (is_valid) {
    std::cout << "✅ " << section_name << " 配置验证通过" << std::endl;
  } else {
    std::cout << "❌ " << section_name << " 配置验证失败" << std::endl;
  }

  return is_valid;
}

// 完整配置验证
void validate_complete_config(const std::string &config_file,
                              const std::string &config_name) {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "📋 验证配置: " << config_name << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  try {
    auto config = YamlDebug::LoadFile(config_file);

    // 分别验证各个配置段
    bool all_valid = true;

    all_valid &=
        validate_config_section(config, "database", create_database_schema());
    all_valid &=
        validate_config_section(config, "server", create_server_schema());
    all_valid &=
        validate_config_section(config, "logging", create_logging_schema());
    all_valid &=
        validate_config_section(config, "cache", create_cache_schema());
    all_valid &=
        validate_config_section(config, "features", create_features_schema());

    // 总体验证结果
    std::cout << "\n📊 总体验证结果: ";
    if (all_valid) {
      std::cout << "✅ 通过" << std::endl;
    } else {
      std::cout << "❌ 失败" << std::endl;
    }

    // 显示详细问题报告（如果有的话）
    if (YamlDebug::GlobalIssueCollector::has_issues()) {
      std::cout << "\n📋 详细问题报告:" << std::endl;
      YamlDebug::GlobalIssueCollector::print_report();
    }

  } catch (const std::exception &e) {
    std::cerr << "❌ 配置文件读取失败: " << e.what() << std::endl;
  }

  // 清空问题收集器，准备下次验证
  YamlDebug::GlobalIssueCollector::clear_issues();
}

// 演示自定义验证器
void demonstrate_custom_validators() {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "🛠️  演示自定义验证器" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  // 创建带自定义验证器的配置模式
  YamlDebug::SchemaBuilder custom_schema;

  custom_schema
      .require("database_url", YAML::NodeType::Scalar, "数据库连接字符串")
      .validate("database_url",
                [](const YamlDebug::DebugNode &node) -> bool {
                  std::string url = node.as<std::string>();
                  // 简单的URL格式验证
                  return url.find("://") != std::string::npos &&
                         url.length() > 10;
                })

      .require("email", YAML::NodeType::Scalar, "管理员邮箱")
      .validate("email",
                [](const YamlDebug::DebugNode &node) -> bool {
                  std::string email = node.as<std::string>();
                  // 简单的邮箱格式验证
                  return email.find("@") != std::string::npos &&
                         email.find(".") != std::string::npos;
                })

      .require("ip_whitelist", YAML::NodeType::Sequence, "IP白名单")
      .validate("ip_whitelist", [](const YamlDebug::DebugNode &node) -> bool {
        if (!node.IsSequence() || node.size() == 0) {
          return false;
        }

        // 检查每个IP地址格式
        for (size_t i = 0; i < node.size(); ++i) {
          std::string ip = node[static_cast<int>(i)].as<std::string>();
          // 简单的IP格式验证
          int dot_count = 0;
          for (char c : ip) {
            if (c == '.')
              dot_count++;
          }
          if (dot_count != 3)
            return false;
        }
        return true;
      });

  // 创建测试配置
  const char *custom_config = R"yaml(
database_url: "postgresql://user:pass@localhost:5432/db"
email: "admin@example.com"
ip_whitelist:
  - "192.168.1.1"
  - "10.0.0.1"
  - "127.0.0.1"
)yaml";

  std::ofstream("custom_config.yaml") << custom_config;

  // 验证自定义配置
  auto config = YamlDebug::LoadFile("custom_config.yaml");
  bool is_valid =
      YamlDebug::ConfigScanner::validate_schema(config, custom_schema);

  std::cout << "自定义验证结果: " << (is_valid ? "✅ 通过" : "❌ 失败")
            << std::endl;

  if (YamlDebug::GlobalIssueCollector::has_issues()) {
    YamlDebug::GlobalIssueCollector::print_report();
  }

  YamlDebug::GlobalIssueCollector::clear_issues();
}

// 演示配置扫描功能
void demonstrate_config_scanning() {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "🔎 演示配置结构扫描" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  // 扫描有效配置
  std::cout << "\n📊 扫描有效配置文件:" << std::endl;
  auto valid_config = YamlDebug::LoadFile("valid_config.yaml");
  YAML_SCAN_CONFIG(valid_config);

  // 分析配置复杂度
  std::cout << "\n📈 分析配置复杂度:" << std::endl;
  YAML_ANALYZE_COMPLEXITY(valid_config);

  // 扫描无效配置
  std::cout << "\n📊 扫描无效配置文件:" << std::endl;
  auto invalid_config = YamlDebug::LoadFile("invalid_config.yaml");
  YAML_SCAN_CONFIG(invalid_config);
}

// 演示配置对比分析
void demonstrate_config_comparison() {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "🔄 演示配置对比分析" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  // 定义预期的配置路径
  std::set<std::string> expected_paths = {"database.host",
                                          "database.port",
                                          "database.username",
                                          "database.password",
                                          "server.listen",
                                          "server.port",
                                          "server.workers",
                                          "server.timeout",
                                          "logging.level",
                                          "logging.file",
                                          "logging.max_size",
                                          "logging.max_files",
                                          "cache.type",
                                          "cache.host",
                                          "cache.port",
                                          "features.authentication",
                                          "features.rate_limiting",
                                          "features.metrics"};

  std::cout << "🎯 检查配置完整性..." << std::endl;

  auto partial_config = YamlDebug::LoadFile("partial_config.yaml");

  // 使用配置扫描器查找未使用的配置项
  // 注意：这是一个模拟的使用场景示例
  std::set<std::string> actually_used_paths = {
      "database.host", "database.port", "database.username", "server.listen",
      "server.port",   "logging.level", "logging.file"};

  YamlDebug::ConfigScanner::find_unused_configs(partial_config,
                                                actually_used_paths);
}

int main() {
  std::cout << "🚀 YAML Debug Library - 配置模式验证示例" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  try {
    // 创建测试配置文件
    create_test_configs();

    // 验证不同的配置文件
    validate_complete_config("valid_config.yaml", "有效配置");
    validate_complete_config("invalid_config.yaml", "无效配置");
    validate_complete_config("partial_config.yaml", "部分配置");

    // 演示自定义验证器
    demonstrate_custom_validators();

    // 演示配置扫描功能
    demonstrate_config_scanning();

    // 演示配置对比分析
    demonstrate_config_comparison();

  } catch (const std::exception &e) {
    std::cerr << "❌ 程序执行异常: " << e.what() << std::endl;
    return 1;
  }

  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "🏁 配置模式验证示例完成" << std::endl;
  std::cout
      << "💡 提示: "
         "配置模式验证可以在应用启动时发现所有配置问题，确保生产环境稳定性"
      << std::endl;

  return 0;
}

/*
主要演示功能:

1. 配置模式定义:
   - 必需字段和可选字段
   - 类型验证
   - 数值范围验证
   - 枚举值验证

2. 分段验证:
   - 按配置段独立验证
   - 清晰的错误定位
   - 详细的验证报告

3. 自定义验证器:
   - URL格式验证
   - 邮箱格式验证
   - 复杂数据结构验证

4. 配置扫描:
   - 结构完整性检查
   - 复杂度分析
   - 潜在问题发现

5. 对比分析:
   - 配置完整性检查
   - 未使用配置发现
   - 配置覆盖率分析

这种方式特别适合在CI/CD流程中集成，确保配置文件的质量和一致性。
*/