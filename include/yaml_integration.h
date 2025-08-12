/**
 * @file yaml_integration.h
 * @brief YAML调试库集成接口 - 提供最小化改动的集成方案
 * @author YAML Debug Library
 * @version 1.0.0
 *
 * 提供零侵入的集成方案:
 * - 便捷宏定义，快速启用调试功能
 * - 命名空间别名，无需修改现有代码
 * - 自动化配置验证和报告
 */

#pragma once

#include "yaml_debug.h"
#include "yaml_scanner.h"
#include <atexit>
#include <memory>

namespace YamlDebug {

//==============================================================================
// 自动报告管理器
//==============================================================================

/**
 * @brief 自动报告管理器 - RAII式管理调试会话
 */
class DebugSession {
private:
  static std::unique_ptr<DebugSession> instance_;
  bool auto_report_on_exit_;
  std::string session_name_;

public:
  /**
   * @brief 构造函数
   */
  explicit DebugSession(const std::string &name = "YAML Debug Session",
                        bool auto_report = true)
      : auto_report_on_exit_(auto_report), session_name_(name) {

    std::cout << "🚀 启动 " << session_name_ << std::endl;
    GlobalIssueCollector::enable(true);
    GlobalIssueCollector::clear_issues();

    // 注册程序退出时的清理函数
    if (auto_report_on_exit_) {
      std::atexit(cleanup_on_exit);
    }
  }

  /**
   * @brief 析构函数
   */
  ~DebugSession() {
    if (auto_report_on_exit_) {
      std::cout << "🏁 结束 " << session_name_ << std::endl;

      if (GlobalIssueCollector::has_issues()) {
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "📋 " << session_name_ << " 问题报告:" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        GlobalIssueCollector::print_report();
      } else {
        std::cout << "✅ " << session_name_ << " 完成，未发现问题" << std::endl;
      }
    }
  }

  /**
   * @brief 获取单例实例
   */
  static DebugSession &get_instance() {
    if (!instance_) {
      instance_ = std::make_unique<DebugSession>();
    }
    return *instance_;
  }

  /**
   * @brief 启动新会话
   */
  static void start_session(const std::string &name = "YAML Debug Session",
                            bool auto_report = true) {
    instance_ = std::make_unique<DebugSession>(name, auto_report);
  }

  /**
   * @brief 结束会话
   */
  static void end_session() { instance_.reset(); }

  /**
   * @brief 启用/禁用详细模式
   */
  void set_verbose(bool verbose = true) {
    GlobalIssueCollector::set_verbose_mode(verbose);
  }

  /**
   * @brief 立即打印当前报告
   */
  void print_current_report() const {
    if (GlobalIssueCollector::has_issues()) {
      std::cout << "\n📋 当前问题报告 (" << session_name_ << "):" << std::endl;
      GlobalIssueCollector::print_report();
    } else {
      std::cout << "✅ 当前无问题 (" << session_name_ << ")" << std::endl;
    }
  }

  /**
   * @brief 获取问题数量
   */
  size_t get_issue_count() const {
    return GlobalIssueCollector::get_issue_count();
  }

private:
  static void cleanup_on_exit() {
    if (instance_) {
      // 程序退出时的清理逻辑已在析构函数中处理
    }
  }
};

// 静态成员定义
std::unique_ptr<DebugSession> DebugSession::instance_ = nullptr;

//==============================================================================
// 配置验证助手
//==============================================================================

/**
 * @brief 配置验证助手类
 */
class ConfigValidator {
public:
  /**
   * @brief 快速验证数据库配置
   */
  static bool validate_database_config(const DebugNode &config) {
    SchemaBuilder builder;
    builder.require("host", YAML::NodeType::Scalar, "数据库主机地址")
        .require("port", YAML::NodeType::Scalar, "数据库端口")
        .range("port", 1, 65535)
        .optional("database", YAML::NodeType::Scalar, "数据库名称")
        .optional("username", YAML::NodeType::Scalar, "用户名")
        .optional("password", YAML::NodeType::Scalar, "密码")
        .optional("ssl", YAML::NodeType::Scalar, "SSL配置")
        .allow_values("ssl", {"true", "false", "require", "prefer"});

    return ConfigScanner::validate_schema(config["database"], builder);
  }

  /**
   * @brief 快速验证服务器配置
   */
  static bool validate_server_config(const DebugNode &config) {
    SchemaBuilder builder;
    builder.require("listen", YAML::NodeType::Scalar, "监听地址")
        .require("port", YAML::NodeType::Scalar, "监听端口")
        .range("port", 1, 65535)
        .optional("workers", YAML::NodeType::Scalar, "工作进程数")
        .range("workers", 1, 128)
        .optional("timeout", YAML::NodeType::Scalar, "超时设置")
        .range("timeout", 1, 3600);

    return ConfigScanner::validate_schema(config["server"], builder);
  }

  /**
   * @brief 快速验证日志配置
   */
  static bool validate_logging_config(const DebugNode &config) {
    SchemaBuilder builder;
    builder.require("level", YAML::NodeType::Scalar, "日志级别")
        .allow_values("level", {"debug", "info", "warn", "error", "fatal"})
        .optional("file", YAML::NodeType::Scalar, "日志文件路径")
        .optional("max_size", YAML::NodeType::Scalar, "最大文件大小")
        .optional("max_files", YAML::NodeType::Scalar, "最大文件数量")
        .range("max_files", 1, 100);

    return ConfigScanner::validate_schema(config["logging"], builder);
  }

  /**
   * @brief 通用Web应用配置验证
   */
  static bool validate_web_app_config(const DebugNode &config) {
    bool all_valid = true;

    std::cout << "🌐 验证Web应用配置..." << std::endl;

    // 验证服务器配置
    if (config["server"].IsDefined()) {
      all_valid &= validate_server_config(config);
    }

    // 验证数据库配置
    if (config["database"].IsDefined()) {
      all_valid &= validate_database_config(config);
    }

    // 验证日志配置
    if (config["logging"].IsDefined()) {
      all_valid &= validate_logging_config(config);
    }

    return all_valid;
  }
};

//==============================================================================
// 性能监控助手
//==============================================================================

/**
 * @brief 性能监控助手
 */
class PerformanceMonitor {
private:
  static std::chrono::high_resolution_clock::time_point start_time_;
  static size_t access_count_;

public:
  /**
   * @brief 开始性能监控
   */
  static void start() {
    start_time_ = std::chrono::high_resolution_clock::now();
    access_count_ = 0;
    std::cout << "⏱️  开始YAML访问性能监控" << std::endl;
  }

  /**
   * @brief 记录访问
   */
  static void record_access() { access_count_++; }

  /**
   * @brief 停止并报告性能
   */
  static void stop_and_report() {
    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
        end_time - start_time_);

    std::cout << "⏹️  YAML访问性能报告:" << std::endl;
    std::cout << "  📊 总访问次数: " << access_count_ << std::endl;
    std::cout << "  ⏱️  总耗时: " << duration.count() << "ms"
              << std::endl;

    if (access_count_ > 0) {
      double avg_time = static_cast<double>(duration.count()) / access_count_;
      std::cout << "  📈 平均访问时间: " << std::fixed << std::setprecision(2)
                << avg_time << "ms" << std::endl;
    }

    // 性能建议
    if (duration.count() > 1000) { // 超过1秒
      std::cout << "💡 建议: YAML配置访问较慢，考虑缓存配置或优化配置结构"
                << std::endl;
    }

    if (access_count_ > 1000) { // 访问次数过多
      std::cout << "💡 建议: YAML配置访问次数较多，考虑缓存常用配置项"
                << std::endl;
    }
  }
};

// 静态成员定义
std::chrono::high_resolution_clock::time_point PerformanceMonitor::start_time_;
size_t PerformanceMonitor::access_count_ = 0;

} // namespace YamlDebug

//==============================================================================
// 便捷宏定义 - 最小化集成接口
//==============================================================================

/**
 * @brief 启用YAML调试的便捷宏
 */
#define YAML_ENABLE_DEBUG() YamlDebug::GlobalIssueCollector::enable(true)

/**
 * @brief 禁用YAML调试的便捷宏
 */
#define YAML_DISABLE_DEBUG() YamlDebug::GlobalIssueCollector::enable(false)

/**
 * @brief 清空调试信息的便捷宏
 */
#define YAML_CLEAR_DEBUG() YamlDebug::GlobalIssueCollector::clear_issues()

/**
 * @brief 打印调试报告的便捷宏
 */
#define YAML_PRINT_REPORT() YamlDebug::GlobalIssueCollector::print_report()

/**
 * @brief 打印简要统计的便捷宏
 */
#define YAML_PRINT_SUMMARY() YamlDebug::GlobalIssueCollector::print_summary()

/**
 * @brief 启动调试会话的便捷宏
 */
#define YAML_START_SESSION(name)                                               \
  YamlDebug::DebugSession::start_session(name, true)

/**
 * @brief 结束调试会话的便捷宏
 */
#define YAML_END_SESSION() YamlDebug::DebugSession::end_session()

/**
 * @brief 创建调试节点的便捷宏（带文件名和行号）
 */
#define YAML_DEBUG_NODE(yaml_node)                                             \
  YamlDebug::DebugNode((yaml_node), "root", __FILE__, __LINE__)

/**
 * @brief 加载YAML文件的便捷宏
 */
#define YAML_LOAD_FILE_DEBUG(filename) YamlDebug::LoadFile(filename)

/**
 * @brief 从字符串加载YAML的便捷宏
 */
#define YAML_LOAD_DEBUG(yaml_content) YamlDebug::Load(yaml_content)

/**
 * @brief 快速验证Web应用配置
 */
#define YAML_VALIDATE_WEB_CONFIG(config)                                       \
  YamlDebug::ConfigValidator::validate_web_app_config(config)

/**
 * @brief 启动性能监控
 */
#define YAML_START_PERFORMANCE_MONITOR() YamlDebug::PerformanceMonitor::start()

/**
 * @brief 停止性能监控并报告
 */
#define YAML_STOP_PERFORMANCE_MONITOR()                                        \
  YamlDebug::PerformanceMonitor::stop_and_report()

//==============================================================================
// 一键集成方案 - 命名空间别名
//==============================================================================

/**
 * @brief 全局调试模式开关
 * 定义此宏后，所有YAML::Node将自动替换为YamlDebug::DebugNode
 */
#ifdef YAML_GLOBAL_DEBUG_MODE

// 重定义YAML命名空间中的关键类型和函数
namespace YAML {
// 类型别名
using Node = YamlDebug::DebugNode;

// 函数别名
inline YamlDebug::DebugNode LoadFile(const std::string &filename) {
  return YamlDebug::LoadFile(filename);
}

inline YamlDebug::DebugNode Load(const std::string &input) {
  return YamlDebug::Load(input);
}
} // namespace YAML

// 自动启动调试会话
namespace {
struct AutoDebugSession {
  AutoDebugSession() {
    YamlDebug::DebugSession::start_session("Auto Debug Session", true);
    std::cout << "🔧 YAML全局调试模式已启用" << std::endl;
  }
};

static AutoDebugSession auto_debug_session;
} // namespace

#endif // YAML_GLOBAL_DEBUG_MODE

//==============================================================================
// 条件编译支持
//==============================================================================

/**
 * @brief 调试模式下的条件执行宏
 */
#ifdef YAML_DEBUG_BUILD
#define YAML_DEBUG_ONLY(code)                                                  \
  do {                                                                         \
    code                                                                       \
  } while (0)
#define YAML_DEBUG_PRINT(msg) std::cout << "[YAML-DEBUG] " << msg << std::endl
#else
#define YAML_DEBUG_ONLY(code)                                                  \
  do {                                                                         \
  } while (0)
#define YAML_DEBUG_PRINT(msg)                                                  \
  do {                                                                         \
  } while (0)
#endif

/**
 * @brief 发布模式下的优化宏
 */
#ifdef YAML_RELEASE_BUILD
#define YAML_RELEASE_ONLY(code)                                                \
  do {                                                                         \
    code                                                                       \
  } while (0)

// 发布模式下自动禁用调试
namespace {
struct AutoDisableDebug {
  AutoDisableDebug() { YamlDebug::GlobalIssueCollector::enable(false); }
};

static AutoDisableDebug auto_disable_debug;
} // namespace
#else
#define YAML_RELEASE_ONLY(code)                                                \
  do {                                                                         \
  } while (0)
#endif

//==============================================================================
// 高级集成宏
//==============================================================================

/**
 * @brief 函数级YAML调试包装器
 */
#define YAML_FUNCTION_DEBUG(func_name)                                         \
  YamlDebug::DebugSession func_debug_session(func_name, false);                \
  func_debug_session.set_verbose(true)

/**
 * @brief 代码块级调试包装器
 */
#define YAML_BLOCK_DEBUG_BEGIN(block_name)                                     \
  {                                                                            \
    YamlDebug::DebugSession block_debug(block_name, false);                    \
    YamlDebug::GlobalIssueCollector::clear_issues();

#define YAML_BLOCK_DEBUG_END()                                                 \
  if (YamlDebug::GlobalIssueCollector::has_issues()) {                         \
    YamlDebug::GlobalIssueCollector::print_summary();                          \
  }                                                                            \
  }

/**
 * @brief 条件调试宏
 */
#define YAML_DEBUG_IF(condition, code)                                         \
  do {                                                                         \
    if (condition) {                                                           \
      YamlDebug::GlobalIssueCollector::enable(true);                           \
      code                                                                     \
    }                                                                          \
  } while (0)

/**
 * @brief 异常安全的调试包装器
 */
#define YAML_SAFE_DEBUG_OPERATION(operation)                                   \
  try {                                                                        \
    operation                                                                  \
  } catch (const std::exception &e) {                                          \
    std::cerr << "🚨 YAML调试操作异常: " << e.what() << std::endl;              \
  }

//==============================================================================
// 快速集成模板
//==============================================================================

/**
 * @brief 完整的YAML配置类模板
 */
template <typename ConfigType = YamlDebug::DebugNode> class YamlConfigManager {
private:
  ConfigType config_;
  std::string config_file_;
  YamlDebug::DebugSession session_;

public:
  explicit YamlConfigManager(const std::string &config_file,
                             const std::string &session_name = "Config Manager")
      : config_file_(config_file), session_(session_name) {

    reload();
  }

  void reload() {
    try {
      if constexpr (std::is_same_v<ConfigType, YamlDebug::DebugNode>) {
        config_ = YamlDebug::LoadFile(config_file_);
      } else {
        config_ = YAML::LoadFile(config_file_);
      }

      std::cout << "📁 配置文件加载成功: " << config_file_ << std::endl;
    } catch (const std::exception &e) {
      std::cerr << "❌ 配置文件加载失败: " << e.what() << std::endl;
      throw;
    }
  }

  const ConfigType &get() const { return config_; }
  ConfigType &get() { return config_; }

  void validate_web_config() {
    if constexpr (std::is_same_v<ConfigType, YamlDebug::DebugNode>) {
      YamlDebug::ConfigValidator::validate_web_app_config(config_);
    }
  }

  void print_report() { session_.print_current_report(); }

  bool has_issues() const { return session_.get_issue_count() > 0; }
};

/**
 * @brief 快速创建配置管理器的便捷函数
 */
template <bool EnableDebug = true>
auto create_config_manager(const std::string &config_file,
                           const std::string &session_name = "Config Manager") {
  if constexpr (EnableDebug) {
    return YamlConfigManager<YamlDebug::DebugNode>(config_file, session_name);
  } else {
    return YamlConfigManager<YAML::Node>(config_file, session_name);
  }
}

//==============================================================================
// 使用示例和最佳实践注释
//==============================================================================

/*
最小化集成使用示例:

1. 零改动集成 - 使用全局调试模式:
   ```cpp
   #define YAML_GLOBAL_DEBUG_MODE
   #include "yaml_integration.h"

   // 原有代码无需任何修改
   auto config = YAML::LoadFile("config.yaml");
   std::string host = config["database"]["host"].as<std::string>();
   // 程序退出时自动显示所有问题
   ```

2. 选择性集成 - 使用调试会话:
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

3. 高级集成 - 使用配置管理器:
   ```cpp
   #include "yaml_integration.h"

   int main() {
       auto config_mgr = create_config_manager<true>("config.yaml", "App
Config");

       config_mgr.validate_web_config();

       auto& config = config_mgr.get();
       std::string host = config["database"]["host"].as<std::string>();

       if (config_mgr.has_issues()) {
           config_mgr.print_report();
           return 1;
       }

       return 0;
   }
   ```

4. 函数级调试:
   ```cpp
   void load_database_config() {
       YAML_FUNCTION_DEBUG("load_database_config");

       auto config = YAML_LOAD_FILE_DEBUG("db.yaml");
       // 函数结束时自动报告这个函数中的YAML访问问题
   }
   ```

5. 条件调试:
   ```cpp
   bool debug_mode = get_debug_flag();
   YAML_DEBUG_IF(debug_mode, {
       auto config = YAML_LOAD_FILE_DEBUG("config.yaml");
       YAML_SCAN_CONFIG(config);
   });
   ```
*/