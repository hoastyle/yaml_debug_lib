/**
 * @file yaml_scanner.h
 * @brief YAML配置扫描和验证工具
 * @author YAML Debug Library
 * @version 1.0.0
 *
 * 提供主动配置扫描和模式验证功能:
 * - 递归扫描配置结构发现潜在问题
 * - 配置模式定义和验证
 * - 运行时监控和报告
 */

#pragma once

#include "yaml_debug.h"
#include <algorithm>
#include <functional>
#include <map>
#include <regex>
#include <set>

namespace YamlDebug {

//==============================================================================
// 配置模式定义
//==============================================================================

/**
 * @brief 配置节点模式定义
 */
struct NodeSchema {
  std::string path;                                 ///< 节点路径
  YAML::NodeType::value expected_type;              ///< 期望类型
  bool required = true;                             ///< 是否必需
  std::function<bool(const DebugNode &)> validator; ///< 自定义验证器
  std::string description;                          ///< 描述信息
  std::set<std::string> allowed_values; ///< 允许的值（用于枚举类型）
  std::pair<double, double> numeric_range = {-1e9, 1e9}; ///< 数值范围

  NodeSchema() = default;

  NodeSchema(const std::string &path_, YAML::NodeType::value type_,
             bool required_ = true)
      : path(path_), expected_type(type_), required(required_) {}

  NodeSchema(const std::string &path_, YAML::NodeType::value type_,
             const std::string &desc_, bool required_ = true)
      : path(path_), expected_type(type_), required(required_),
        description(desc_) {}
};

/**
 * @brief 配置模式构建器
 */
class SchemaBuilder {
private:
  std::vector<NodeSchema> schemas_;

public:
  /**
   * @brief 添加必需的配置项
   */
  SchemaBuilder &require(const std::string &path, YAML::NodeType::value type,
                         const std::string &description = "") {
    schemas_.emplace_back(path, type, description, true);
    return *this;
  }

  /**
   * @brief 添加可选的配置项
   */
  SchemaBuilder &optional(const std::string &path, YAML::NodeType::value type,
                          const std::string &description = "") {
    schemas_.emplace_back(path, type, description, false);
    return *this;
  }

  /**
   * @brief 为指定路径添加自定义验证器
   */
  SchemaBuilder &validate(const std::string &path,
                          std::function<bool(const DebugNode &)> validator) {
    auto it = std::find_if(
        schemas_.begin(), schemas_.end(),
        [&path](const NodeSchema &schema) { return schema.path == path; });

    if (it != schemas_.end()) {
      it->validator = validator;
    }
    return *this;
  }

  /**
   * @brief 为标量节点指定允许的值
   */
  SchemaBuilder &allow_values(const std::string &path,
                              const std::set<std::string> &values) {
    auto it = std::find_if(
        schemas_.begin(), schemas_.end(),
        [&path](const NodeSchema &schema) { return schema.path == path; });

    if (it != schemas_.end()) {
      it->allowed_values = values;
    }
    return *this;
  }

  /**
   * @brief 为数值节点指定范围
   */
  SchemaBuilder &range(const std::string &path, double min_val,
                       double max_val) {
    auto it = std::find_if(
        schemas_.begin(), schemas_.end(),
        [&path](const NodeSchema &schema) { return schema.path == path; });

    if (it != schemas_.end()) {
      it->numeric_range = {min_val, max_val};
    }
    return *this;
  }

  /**
   * @brief 获取构建的模式
   */
  const std::vector<NodeSchema> &get_schemas() const { return schemas_; }

  /**
   * @brief 清空所有模式
   */
  void clear() { schemas_.clear(); }
};

//==============================================================================
// 配置扫描器
//==============================================================================

/**
 * @brief 配置扫描器 - 主动扫描和验证工具
 */
class ConfigScanner {
public:
  /**
   * @brief 扫描配置文件，发现所有潜在问题
   */
  static void scan_config(const DebugNode &config,
                          const std::string &config_name = "config") {
    std::cout << "🔍 开始扫描配置: " << config_name << std::endl;

    // 启用收集器
    GlobalIssueCollector::enable(true);
    GlobalIssueCollector::clear_issues();

    // 递归扫描所有节点
    std::set<std::string> visited_paths;
    scan_node_recursive(config.raw(), config_name, visited_paths);

    std::cout << "✅ 扫描完成，发现 " << visited_paths.size() << " 个配置节点"
              << std::endl;

    // 输出统计信息
    print_scan_statistics(visited_paths);

    // 如果有问题，输出报告
    if (GlobalIssueCollector::has_issues()) {
      GlobalIssueCollector::print_summary();
    } else {
      std::cout << "✅ 配置结构完整，未发现问题" << std::endl;
    }
  }

  /**
   * @brief 验证配置模式
   */
  static bool validate_schema(const DebugNode &config,
                              const std::vector<NodeSchema> &schemas) {
    std::cout << "📋 开始验证配置模式 (" << schemas.size() << " 个规则)..."
              << std::endl;

    GlobalIssueCollector::clear_issues();
    GlobalIssueCollector::enable(true);

    bool all_valid = true;

    for (const auto &schema : schemas) {
      if (!validate_single_schema(config, schema)) {
        all_valid = false;
      }
    }

    // 输出验证结果
    if (all_valid && !GlobalIssueCollector::has_issues()) {
      std::cout << "✅ 配置模式验证通过" << std::endl;
    } else {
      std::cout << "❌ 配置模式验证失败" << std::endl;
      GlobalIssueCollector::print_report();
    }

    return all_valid && !GlobalIssueCollector::has_issues();
  }

  /**
   * @brief 便捷的模式验证（使用SchemaBuilder）
   */
  static bool validate_schema(const DebugNode &config,
                              const SchemaBuilder &builder) {
    return validate_schema(config, builder.get_schemas());
  }

  /**
   * @brief 查找配置中的死代码（未使用的配置项）
   */
  static void find_unused_configs(const DebugNode &config,
                                  const std::set<std::string> &used_paths) {
    std::cout << "🔍 查找未使用的配置项..." << std::endl;

    std::set<std::string> all_paths;
    collect_all_paths(config.raw(), "", all_paths);

    std::vector<std::string> unused_paths;
    for (const auto &path : all_paths) {
      if (used_paths.find(path) == used_paths.end()) {
        unused_paths.push_back(path);
      }
    }

    if (unused_paths.empty()) {
      std::cout << "✅ 所有配置项都被使用" << std::endl;
    } else {
      std::cout << "⚠️  发现 " << unused_paths.size()
                << " 个未使用的配置项:" << std::endl;
      for (const auto &path : unused_paths) {
        std::cout << "  - " << path << std::endl;
      }
    }
  }

  /**
   * @brief 运行时监控模式
   */
  static void start_monitoring(bool verbose = false) {
    GlobalIssueCollector::enable(true);
    GlobalIssueCollector::set_verbose_mode(verbose);
    GlobalIssueCollector::clear_issues();
    std::cout << "🎯 YAML访问监控已启动" << (verbose ? " (详细模式)" : "")
              << std::endl;
  }

  /**
   * @brief 停止监控并输出报告
   */
  static void stop_monitoring_and_report(bool detailed = true) {
    std::cout << "🛑 YAML访问监控已停止" << std::endl;

    if (detailed) {
      GlobalIssueCollector::print_report();
    } else {
      GlobalIssueCollector::print_summary();
    }

    GlobalIssueCollector::set_verbose_mode(false);
    GlobalIssueCollector::enable(false);
  }

  /**
   * @brief 分析配置复杂度
   */
  static void analyze_complexity(const DebugNode &config) {
    std::cout << "📊 分析配置复杂度..." << std::endl;

    ConfigStats stats;
    analyze_node_complexity(config.raw(), "", stats);

    std::cout << "  📄 总节点数: " << stats.total_nodes << std::endl;
    std::cout << "  📁 映射节点: " << stats.map_nodes << std::endl;
    std::cout << "  📋 序列节点: " << stats.sequence_nodes << std::endl;
    std::cout << "  📝 标量节点: " << stats.scalar_nodes << std::endl;
    std::cout << "  🔢 最大深度: " << stats.max_depth << std::endl;
    std::cout << "  🔀 最大分支: " << stats.max_branches << std::endl;

    // 复杂度评级
    int complexity_score = calculate_complexity_score(stats);
    std::string rating = get_complexity_rating(complexity_score);
    std::cout << "  💯 复杂度评分: " << complexity_score << "/100 (" << rating
              << ")" << std::endl;
  }

private:
  struct ConfigStats {
    int total_nodes = 0;
    int map_nodes = 0;
    int sequence_nodes = 0;
    int scalar_nodes = 0;
    int max_depth = 0;
    int max_branches = 0;
  };

  /**
   * @brief 递归扫描节点
   */
  static void scan_node_recursive(const YAML::Node &node,
                                  const std::string &path,
                                  std::set<std::string> &visited_paths,
                                  int depth = 0) {
    visited_paths.insert(path);

    if (node.IsMap()) {
      for (const auto &pair : node) {
        try {
          std::string key = pair.first.as<std::string>();
          std::string new_path = path.empty() ? key : (path + "." + key);
          scan_node_recursive(pair.second, new_path, visited_paths, depth + 1);
        } catch (const YAML::Exception &e) {
          AccessIssue issue(path + ".[invalid_key]", "scan_error",
                            "扫描时发现无效键: " + std::string(e.what()));
          GlobalIssueCollector::record_issue(issue);
        }
      }
    } else if (node.IsSequence()) {
      for (size_t i = 0; i < node.size(); ++i) {
        std::string new_path = path + "[" + std::to_string(i) + "]";
        scan_node_recursive(node[i], new_path, visited_paths, depth + 1);
      }
    }
    // Scalar节点不需要进一步扫描
  }

  /**
   * @brief 验证单个模式规则
   */
  static bool validate_single_schema(const DebugNode &config,
                                     const NodeSchema &schema) {
    DebugNode node = get_node_by_path(config, schema.path);

    // 检查必需节点
    if (!node.IsDefined()) {
      if (schema.required) {
        AccessIssue issue(schema.path, "missing_required",
                          "缺少必需的配置项: " + schema.description);
        GlobalIssueCollector::record_issue(issue);
        return false;
      }
      return true; // 可选节点可以不存在
    }

    // 检查类型匹配
    if (node.Type() != schema.expected_type) {
      AccessIssue issue(
          schema.path, "type_mismatch", 
          "配置类型不匹配: " + schema.description + " (期望: " + 
          get_type_name(schema.expected_type) + ", 实际: " + get_type_name(node.Type()) + ")");
      GlobalIssueCollector::record_issue(issue);
      return false;
    }

    // 检查允许的值
    if (!schema.allowed_values.empty() && node.IsScalar()) {
      try {
        std::string value = node.as<std::string>();
        if (schema.allowed_values.find(value) == schema.allowed_values.end()) {
          AccessIssue issue(schema.path, "invalid_value",
                            "配置值不在允许范围内: " + value + " (允许值: " +
                                join_strings(schema.allowed_values) + ")");
          GlobalIssueCollector::record_issue(issue);
          return false;
        }
      } catch (const YAML::Exception &) {
        // 类型转换失败已在上面处理
      }
    }

    // 检查数值范围
    if (node.IsScalar() && (schema.expected_type == YAML::NodeType::Scalar)) {
      try {
        double value = node.as<double>();
        if (value < schema.numeric_range.first ||
            value > schema.numeric_range.second) {
          AccessIssue issue(
              schema.path, "out_of_range",
              "数值超出允许范围: " + std::to_string(value) +
                  " (范围: " + std::to_string(schema.numeric_range.first) +
                  " ~ " + std::to_string(schema.numeric_range.second) + ")");
          GlobalIssueCollector::record_issue(issue);
          return false;
        }
      } catch (const YAML::Exception &) {
        // 不是数值类型，跳过范围检查
      }
    }

    // 执行自定义验证器
    if (schema.validator && !schema.validator(node)) {
      AccessIssue issue(schema.path, "custom_validation_failed",
                        "自定义验证失败: " + schema.description);
      GlobalIssueCollector::record_issue(issue);
      return false;
    }

    return true;
  }

  /**
   * @brief 根据路径获取节点
   */
  static DebugNode get_node_by_path(const DebugNode &root,
                                    const std::string &path) {
    std::vector<std::string> keys = split_path(path);
    DebugNode current = root;

    for (const auto &key : keys) {
      if (is_array_index(key)) {
        int index = extract_array_index(key);
        current = current[index];
      } else {
        current = current[key];
      }

      if (!current.IsDefined()) {
        break;
      }
    }

    return current;
  }

  /**
   * @brief 分割路径字符串
   */
  static std::vector<std::string> split_path(const std::string &path) {
    std::vector<std::string> result;
    std::stringstream ss(path);
    std::string item;

    while (std::getline(ss, item, '.')) {
      if (!item.empty()) {
        result.push_back(item);
      }
    }

    return result;
  }

  /**
   * @brief 检查是否是数组索引格式
   */
  static bool is_array_index(const std::string &key) {
    std::regex array_regex(R"(.*\[(\d+)\])");
    return std::regex_match(key, array_regex);
  }

  /**
   * @brief 提取数组索引
   */
  static int extract_array_index(const std::string &key) {
    std::regex array_regex(R"(.*\[(\d+)\])");
    std::smatch matches;

    if (std::regex_match(key, matches, array_regex)) {
      return std::stoi(matches[1].str());
    }

    return 0;
  }

  /**
   * @brief 获取类型名称
   */
  static std::string get_type_name(YAML::NodeType::value type) {
    switch (type) {
    case YAML::NodeType::Scalar:
      return "Scalar";
    case YAML::NodeType::Sequence:
      return "Sequence";
    case YAML::NodeType::Map:
      return "Map";
    case YAML::NodeType::Null:
      return "Null";
    case YAML::NodeType::Undefined:
      return "Undefined";
    default:
      return "Unknown";
    }
  }

  /**
   * @brief 连接字符串集合
   */
  static std::string join_strings(const std::set<std::string> &strings,
                                  const std::string &delimiter = ", ") {
    std::string result;
    bool first = true;

    for (const auto &str : strings) {
      if (!first)
        result += delimiter;
      result += str;
      first = false;
    }

    return result;
  }

  /**
   * @brief 收集所有路径
   */
  static void collect_all_paths(const YAML::Node &node, const std::string &path,
                                std::set<std::string> &all_paths) {
    if (!path.empty()) {
      all_paths.insert(path);
    }

    if (node.IsMap()) {
      for (const auto &pair : node) {
        std::string key = pair.first.as<std::string>();
        std::string new_path = path.empty() ? key : (path + "." + key);
        collect_all_paths(pair.second, new_path, all_paths);
      }
    } else if (node.IsSequence()) {
      for (size_t i = 0; i < node.size(); ++i) {
        std::string new_path = path + "[" + std::to_string(i) + "]";
        collect_all_paths(node[i], new_path, all_paths);
      }
    }
  }

  /**
   * @brief 打印扫描统计信息
   */
  static void
  print_scan_statistics(const std::set<std::string> &visited_paths) {
    int map_count = 0, sequence_count = 0, scalar_count = 0;
    int max_depth = 0;

    for (const auto &path : visited_paths) {
      int depth = std::count(path.begin(), path.end(), '.') +
                  std::count(path.begin(), path.end(), '[');
      max_depth = std::max(max_depth, depth);

      // 简单的类型统计（基于路径格式）
      if (path.find('[') != std::string::npos) {
        sequence_count++;
      } else if (path.find('.') != std::string::npos || path.empty()) {
        if (path.empty() || path.back() == '.') {
          map_count++;
        } else {
          scalar_count++;
        }
      } else {
        scalar_count++;
      }
    }

    std::cout << "📊 配置统计: Map(" << map_count << ") Sequence("
              << sequence_count << ") Scalar(" << scalar_count << ") MaxDepth("
              << max_depth << ")" << std::endl;
  }

  /**
   * @brief 分析节点复杂度
   */
  static void analyze_node_complexity(const YAML::Node &node,
                                      const std::string &path,
                                      ConfigStats &stats, int depth = 0) {
    stats.total_nodes++;
    stats.max_depth = std::max(stats.max_depth, depth);

    if (node.IsMap()) {
      stats.map_nodes++;
      stats.max_branches =
          std::max(stats.max_branches, static_cast<int>(node.size()));

      for (const auto &pair : node) {
        std::string key = pair.first.as<std::string>();
        std::string new_path = path.empty() ? key : (path + "." + key);
        analyze_node_complexity(pair.second, new_path, stats, depth + 1);
      }
    } else if (node.IsSequence()) {
      stats.sequence_nodes++;
      stats.max_branches =
          std::max(stats.max_branches, static_cast<int>(node.size()));

      for (size_t i = 0; i < node.size(); ++i) {
        std::string new_path = path + "[" + std::to_string(i) + "]";
        analyze_node_complexity(node[i], new_path, stats, depth + 1);
      }
    } else {
      stats.scalar_nodes++;
    }
  }

  /**
   * @brief 计算复杂度评分
   */
  static int calculate_complexity_score(const ConfigStats &stats) {
    // 基于多个因素计算复杂度评分 (0-100)
    int score = 0;

    // 节点数量影响 (0-30分)
    score += std::min(30, stats.total_nodes / 5);

    // 深度影响 (0-25分)
    score += std::min(25, stats.max_depth * 3);

    // 分支影响 (0-25分)
    score += std::min(25, stats.max_branches * 2);

    // 结构复杂性影响 (0-20分)
    int structure_complexity = (stats.map_nodes + stats.sequence_nodes) * 100 /
                               std::max(1, stats.total_nodes);
    score += std::min(20, structure_complexity / 5);

    return std::min(100, score);
  }

  /**
   * @brief 获取复杂度评级
   */
  static std::string get_complexity_rating(int score) {
    if (score <= 20)
      return "简单";
    if (score <= 40)
      return "中等";
    if (score <= 60)
      return "复杂";
    if (score <= 80)
      return "很复杂";
    return "极其复杂";
  }
};

//==============================================================================
// 便捷宏定义
//==============================================================================

/**
 * @brief 启动监控的便捷宏
 */
#define YAML_START_MONITORING(verbose)                                         \
  YamlDebug::ConfigScanner::start_monitoring(verbose)

/**
 * @brief 停止监控的便捷宏
 */
#define YAML_STOP_MONITORING(detailed)                                         \
  YamlDebug::ConfigScanner::stop_monitoring_and_report(detailed)

/**
 * @brief 扫描配置的便捷宏
 */
#define YAML_SCAN_CONFIG(config)                                               \
  YamlDebug::ConfigScanner::scan_config(config, #config)

/**
 * @brief 分析复杂度的便捷宏
 */
#define YAML_ANALYZE_COMPLEXITY(config)                                        \
  YamlDebug::ConfigScanner::analyze_complexity(config)

} // namespace YamlDebug