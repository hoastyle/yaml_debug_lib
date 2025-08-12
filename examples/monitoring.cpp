/**
 * @file monitoring.cpp
 * @brief YAML Debug Library 运行时监控示例
 *
 * 演示如何使用运行时监控功能来发现配置访问问题
 * 适用于需要精确控制调试范围的场景
 */

#include <chrono>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

// 不使用全局调试模式，而是手动控制
#include "../include/yaml_integration.h"

// 模拟Web应用配置管理器
class WebAppConfig {
private:
  YamlDebug::DebugNode config_;
  std::string config_file_;

public:
  explicit WebAppConfig(const std::string &config_file)
      : config_file_(config_file) {
    reload();
  }

  void reload() {
    std::cout << "🔄 重新加载配置文件: " << config_file_ << std::endl;
    config_ = YamlDebug::LoadFile(config_file_);
  }

  // 数据库配置访问
  void setup_database() {
    std::cout << "🗄️  设置数据库连接..." << std::endl;

    auto db_config = config_["database"];

    std::string host = db_config["host"].as<std::string>();
    int port = db_config["port"].as<int>();
    std::string database = db_config["name"].as<std::string>();

    // 这些配置项可能不存在
    std::string username =
        db_config["username"].as<std::string>("default_user");
    std::string password = db_config["password"].as<std::string>("");
    int pool_size = db_config["pool"]["size"].as<int>(10);
    int timeout = db_config["pool"]["timeout"].as<int>(30);
    (void)username; (void)password; (void)pool_size; (void)timeout; // 避免未使用变量警告

    std::cout << "  ✅ 数据库配置: " << host << ":" << port << "/" << database
              << std::endl;
  }

  // 服务器配置访问
  void setup_server() {
    std::cout << "🌐 设置服务器..." << std::endl;

    auto server_config = config_["server"];

    std::string listen = server_config["listen"].as<std::string>("0.0.0.0");
    int port = server_config["port"].as<int>();
    int workers = server_config["workers"].as<int>(4);

    // 访问可能不存在的高级配置
    bool enable_ssl = server_config["ssl"]["enabled"].as<bool>(false);
    std::string cert_file = server_config["ssl"]["cert"].as<std::string>("");
    std::string key_file = server_config["ssl"]["key"].as<std::string>("");
    (void)enable_ssl; (void)cert_file; (void)key_file; // 避免未使用变量警告

    std::cout << "  ✅ 服务器配置: " << listen << ":" << port
              << " (workers: " << workers << ")" << std::endl;
  }

  // 日志配置访问
  void setup_logging() {
    std::cout << "📝 设置日志..." << std::endl;

    auto log_config = config_["logging"];

    std::string level = log_config["level"].as<std::string>("info");
    std::string file = log_config["file"].as<std::string>("/var/log/app.log");

    // 访问日志轮转配置
    std::string max_size =
        log_config["rotation"]["max_size"].as<std::string>("100MB");
    int max_files = log_config["rotation"]["max_files"].as<int>(10);
    (void)max_size; (void)max_files; // 避免未使用变量警告

    std::cout << "  ✅ 日志配置: " << level << " -> " << file << std::endl;
  }

  // 缓存配置访问
  void setup_cache() {
    std::cout << "⚡ 设置缓存..." << std::endl;

    auto cache_config = config_["cache"];

    // 这个配置段可能完全不存在
    std::string type = cache_config["type"].as<std::string>("memory");
    std::string host =
        cache_config["redis"]["host"].as<std::string>("localhost");
    int port = cache_config["redis"]["port"].as<int>(6379);
    int db = cache_config["redis"]["db"].as<int>(0);
    (void)host; (void)port; (void)db; // 避免未使用变量警告

    std::cout << "  ✅ 缓存配置: " << type << std::endl;
  }

  // 第三方服务配置
  void setup_external_services() {
    std::cout << "🔌 设置外部服务..." << std::endl;

    // 访问可能不存在的服务配置 - 使用安全的默认值访问
    auto email_config = config_["services"]["email"];
    std::string smtp_host = email_config["smtp"]["host"].as<std::string>("localhost");
    int smtp_port = email_config["smtp"]["port"].as<int>(587);

    auto payment_config = config_["services"]["payment"];
    std::string api_key = payment_config["api_key"].as<std::string>("test_key");
    std::string webhook_url = payment_config["webhook_url"].as<std::string>("http://localhost/webhook");
    (void)smtp_host; (void)smtp_port; (void)api_key; (void)webhook_url; // 避免未使用变量警告

    std::cout << "  ✅ 外部服务配置完成" << std::endl;
  }
};

// 创建复杂的测试配置文件
void create_complex_config() {
  std::cout << "🔧 创建复杂的测试配置文件..." << std::endl;

  const char *config_content = R"yaml(
# 复杂Web应用配置文件
database:
  host: "db.example.com"
  port: 5432
  name: "webapp_db"
  # 故意缺少 username 和 password
  # pool 配置完全缺失

server:
  # listen 字段缺失，将使用默认值
  port: 8080
  workers: 8
  # ssl 配置完全缺失

logging:
  level: "debug"
  file: "/var/log/webapp.log"
  # rotation 配置缺失

# cache 配置完全缺失

# services 配置部分缺失
services:
  email:
    # smtp 配置缺失
    provider: "sendgrid"
  # payment 配置完全缺失
)yaml";

  std::ofstream file("webapp_config.yaml");
  file << config_content;
  file.close();

  std::cout << "✅ 复杂配置文件创建完成" << std::endl;
}

// 演示不同监控模式
void demonstrate_monitoring_modes() {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "🎯 演示不同监控模式" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  WebAppConfig app_config("webapp_config.yaml");

  // 模式1: 基本监控模式
  std::cout << "\n📊 模式1: 基本监控模式" << std::endl;
  std::cout << std::string(40, '-') << std::endl;

  YAML_START_MONITORING(false); // 不启用详细模式

  app_config.setup_database();
  app_config.setup_server();

  YAML_STOP_MONITORING(false); // 只显示统计摘要

  // 模式2: 详细监控模式
  std::cout << "\n📊 模式2: 详细监控模式" << std::endl;
  std::cout << std::string(40, '-') << std::endl;

  YAML_START_MONITORING(true); // 启用详细模式，实时显示问题

  app_config.setup_logging();
  app_config.setup_cache();

  YAML_STOP_MONITORING(true); // 显示完整报告

  // 模式3: 函数级监控
  std::cout << "\n📊 模式3: 函数级监控" << std::endl;
  std::cout << std::string(40, '-') << std::endl;

  {
    YAML_FUNCTION_DEBUG("setup_external_services");
    app_config.setup_external_services();
    // 函数结束时自动显示该函数的问题报告
  }
}

// 演示代码块级监控
void demonstrate_block_monitoring() {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "🔍 演示代码块级监控" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  WebAppConfig app_config("webapp_config.yaml");

  // 监控特定代码块
  YAML_BLOCK_DEBUG_BEGIN("Database Setup Block");

  app_config.setup_database();

  // 在代码块中间检查问题
  if (YamlDebug::GlobalIssueCollector::has_issues()) {
    std::cout << "⚠️  代码块中发现问题，继续执行..."
              << std::endl;
  }

  YAML_BLOCK_DEBUG_END();

  // 另一个代码块
  YAML_BLOCK_DEBUG_BEGIN("All Services Setup Block");

  app_config.setup_server();
  app_config.setup_logging();
  app_config.setup_cache();
  app_config.setup_external_services();

  YAML_BLOCK_DEBUG_END();
}

// 演示条件监控
void demonstrate_conditional_monitoring() {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "🎛️  演示条件监控" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  WebAppConfig app_config("webapp_config.yaml");

  // 模拟不同的运行环境
  std::vector<std::string> environments = {"development", "testing",
                                           "production"};

  for (const auto &env : environments) {
    std::cout << "\n🌍 环境: " << env << std::endl;

    // 只在开发和测试环境启用详细监控
    bool enable_debug = (env == "development" || env == "testing");

    YAML_DEBUG_IF(enable_debug, {
      std::cout << "  🔧 启用了调试模式" << std::endl;
      app_config.setup_database();
      app_config.setup_server();

      if (YamlDebug::GlobalIssueCollector::has_issues()) {
        YamlDebug::GlobalIssueCollector::print_summary();
        YamlDebug::GlobalIssueCollector::clear_issues();
      }
    });

    if (!enable_debug) {
      std::cout << "  🔒 生产环境，调试已禁用" << std::endl;
      // 在生产环境中正常运行，不记录调试信息
      app_config.setup_database();
      app_config.setup_server();
    }
  }
}

// 演示性能监控
void demonstrate_performance_monitoring() {
  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "⏱️  演示性能监控" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  WebAppConfig app_config("webapp_config.yaml");

  // 启动性能监控
  YAML_START_PERFORMANCE_MONITOR();

  // 模拟多次配置访问
  for (int i = 0; i < 5; ++i) {
    std::cout << "🔄 第 " << (i + 1) << " 次配置访问" << std::endl;

    app_config.setup_database();
    app_config.setup_server();
    app_config.setup_logging();

    // 模拟处理延迟
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    YamlDebug::PerformanceMonitor::record_access();
  }

  // 停止性能监控并显示报告
  YAML_STOP_PERFORMANCE_MONITOR();
}

int main() {
  std::cout << "🚀 YAML Debug Library - 运行时监控示例" << std::endl;
  std::cout << std::string(60, '=') << std::endl;

  try {
    // 创建测试配置
    create_complex_config();

    // 演示不同的监控模式
    demonstrate_monitoring_modes();

    // 演示代码块级监控
    demonstrate_block_monitoring();

    // 演示条件监控
    demonstrate_conditional_monitoring();

    // 演示性能监控
    demonstrate_performance_monitoring();

  } catch (const std::exception &e) {
    std::cerr << "❌ 程序执行异常: " << e.what() << std::endl;
    return 1;
  }

  std::cout << "\n" << std::string(60, '=') << std::endl;
  std::cout << "🏁 运行时监控示例完成" << std::endl;
  std::cout << "💡 提示: 这个示例展示了如何精确控制YAML调试的范围和详细程度"
            << std::endl;

  return 0;
}

/*
主要特性演示:

1. 基本监控模式:
   - 简单的启动/停止监控
   - 只显示问题统计摘要

2. 详细监控模式:
   - 实时显示访问问题
   - 显示完整的问题报告

3. 函数级监控:
   - 使用RAII自动管理监控范围
   - 函数结束时自动报告

4. 代码块级监控:
   - 精确控制监控的代码范围
   - 支持嵌套监控

5. 条件监控:
   - 根据运行环境启用/禁用
   - 适用于不同部署场景

6. 性能监控:
   - 统计YAML访问次数和耗时
   - 提供性能优化建议

这种方式给开发者最大的灵活性来控制何时、如何进行YAML配置调试。
*/