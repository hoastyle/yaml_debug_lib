/**
 * @file yaml_debug.h
 * @brief YAML-CPP调试库核心组件 - 透明代理和异常收集
 * @author YAML Debug Library
 * @version 1.0.0
 *
 * 提供零侵入的YAML配置访问调试能力:
 * - 自动记录所有节点访问路径和源码位置
 * - 全局异常收集和分类报告
 * - 透明代理，无需修改现有代码
 */

#pragma once

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <typeinfo>
#include <unordered_set>
#include <vector>
#include <yaml-cpp/yaml.h>

namespace YamlDebug {

//==============================================================================
// 前置声明
//==============================================================================

class DebugNode;
class GlobalIssueCollector;

//==============================================================================
// 异常信息结构
//==============================================================================

/**
 * @brief YAML访问问题信息结构
 */
struct AccessIssue {
  std::string path;          ///< 访问路径 "config.database.host"
  std::string key;           ///< 访问的键
  std::string issue_type;    ///< 问题类型: "undefined", "type_mismatch",
                             ///< "conversion_failed"
  std::string file;          ///< 源文件路径
  int line;                  ///< 源代码行号
  std::string expected_type; ///< 期望类型
  std::string actual_type;   ///< 实际类型
  std::string message;       ///< 详细错误信息
  std::string timestamp;     ///< 时间戳

  AccessIssue() : line(0) {}

  AccessIssue(const std::string &path_, const std::string &issue_type_,
              const std::string &message_, const std::string &file_ = "",
              int line_ = 0)
      : path(path_), issue_type(issue_type_), file(file_), line(line_),
        message(message_) {
    timestamp = getCurrentTimestamp();
  }

private:
  std::string getCurrentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
  }
};

//==============================================================================
// 全局异常收集器
//==============================================================================

/**
 * @brief 全局异常收集器 - 单例模式管理所有配置访问问题
 */
class GlobalIssueCollector {
private:
  static std::vector<AccessIssue> issues_;
  static std::unordered_set<std::string> reported_paths_;
  static bool enabled_;
  static bool verbose_mode_;

public:
  /**
   * @brief 启用/禁用异常收集
   */
  static void enable(bool enable = true) { enabled_ = enable; }

  /**
   * @brief 检查是否启用
   */
  static bool is_enabled() { return enabled_; }

  /**
   * @brief 启用/禁用详细模式
   */
  static void set_verbose_mode(bool verbose = true) { verbose_mode_ = verbose; }

  /**
   * @brief 记录访问问题
   */
  static void record_issue(const AccessIssue &issue) {
    if (!enabled_)
      return;

    // 生成唯一键防止重复报告
    std::string unique_key =
        issue.path + ":" + issue.file + ":" + std::to_string(issue.line);
    if (reported_paths_.find(unique_key) != reported_paths_.end()) {
      return; // 已报告过
    }

    issues_.push_back(issue);
    reported_paths_.insert(unique_key);

    // 实时输出（如果启用了详细模式）
    if (verbose_mode_) {
      std::cerr << "⚠️  [YAML-DEBUG] " << issue.timestamp << " | "
                << issue.issue_type << " | " << issue.path << " | "
                << issue.message;
      if (!issue.file.empty()) {
        std::cerr << " (" << issue.file << ":" << issue.line << ")";
      }
      std::cerr << std::endl;
    }
  }

  /**
   * @brief 获取所有问题
   */
  static const std::vector<AccessIssue> &get_issues() { return issues_; }

  /**
   * @brief 清空所有问题
   */
  static void clear_issues() {
    issues_.clear();
    reported_paths_.clear();
  }

  /**
   * @brief 检查是否有问题
   */
  static bool has_issues() { return !issues_.empty(); }

  /**
   * @brief 获取问题数量
   */
  static size_t get_issue_count() { return issues_.size(); }

  /**
   * @brief 打印详细报告
   */
  static void print_report() {
    if (issues_.empty()) {
      std::cout << "✅ 没有发现YAML配置访问问题" << std::endl;
      return;
    }

    std::cout << "\n🔍 YAML配置访问问题报告 (" << issues_.size() << "个问题):\n";
    std::cout << std::string(80, '=') << std::endl;

    // 按问题类型分组
    std::map<std::string, std::vector<AccessIssue>> grouped_issues;
    for (const auto &issue : issues_) {
      grouped_issues[issue.issue_type].push_back(issue);
    }

    int problem_index = 1;
    for (const auto &[type, type_issues] : grouped_issues) {
      std::cout << "\n📂 " << get_issue_type_description(type) << " ("
                << type_issues.size() << "个):\n";

      for (const auto &issue : type_issues) {
        std::cout << "\n  问题 " << problem_index++ << ":\n";
        std::cout << "    📍 位置: ";
        if (!issue.file.empty()) {
          std::cout << issue.file << ":" << issue.line;
        } else {
          std::cout << "未知位置";
        }
        std::cout << std::endl;

        std::cout << "    🔑 路径: " << issue.path << std::endl;
        std::cout << "    💬 详情: " << issue.message << std::endl;

        if (!issue.expected_type.empty()) {
          std::cout << "    🎯 期望: " << issue.expected_type;
          if (!issue.actual_type.empty()) {
            std::cout << ", 实际: " << issue.actual_type;
          }
          std::cout << std::endl;
        }

        if (!issue.timestamp.empty()) {
          std::cout << "    ⏰ 时间: " << issue.timestamp << std::endl;
        }
      }
    }

    std::cout << "\n" << std::string(80, '=') << std::endl;
    std::cout << "💡 提示: 修复这些问题可以避免运行时异常和配置错误"
              << std::endl;
  }

  /**
   * @brief 打印简要统计
   */
  static void print_summary() {
    if (issues_.empty()) {
      std::cout << "✅ YAML配置访问检查通过" << std::endl;
      return;
    }

    std::map<std::string, int> type_count;
    for (const auto &issue : issues_) {
      type_count[issue.issue_type]++;
    }

    std::cout << "⚠️  YAML配置问题统计: ";
    bool first = true;
    for (const auto &[type, count] : type_count) {
      if (!first)
        std::cout << ", ";
      std::cout << get_issue_type_description(type) << "(" << count << ")";
      first = false;
    }
    std::cout << std::endl;
  }

private:
  static std::string get_issue_type_description(const std::string &type) {
    if (type == "undefined")
      return "未定义节点";
    if (type == "type_mismatch")
      return "类型不匹配";
    if (type == "conversion_failed")
      return "转换失败";
    if (type == "invalid_node")
      return "无效节点";
    if (type == "undefined_with_fallback")
      return "使用默认值";
    if (type == "conversion_failed_with_fallback")
      return "转换失败(已回退)";
    return type;
  }
};

// 静态成员定义
std::vector<AccessIssue> GlobalIssueCollector::issues_;
std::unordered_set<std::string> GlobalIssueCollector::reported_paths_;
bool GlobalIssueCollector::enabled_ = true;
bool GlobalIssueCollector::verbose_mode_ = false;

//==============================================================================
// DebugNode 调试节点包装器
//==============================================================================

/**
 * @brief YAML::Node的调试包装器，透明代理所有操作并自动记录问题
 */
class DebugNode {
private:
  YAML::Node node_;  ///< 原始YAML节点
  std::string path_; ///< 当前节点路径
  std::string file_; ///< 调用文件
  int line_;         ///< 调用行号

  /**
   * @brief 获取节点类型名称
   */
  std::string node_type_name(YAML::NodeType::value type) const {
    switch (type) {
    case YAML::NodeType::Undefined:
      return "Undefined";
    case YAML::NodeType::Null:
      return "Null";
    case YAML::NodeType::Scalar:
      return "Scalar";
    case YAML::NodeType::Sequence:
      return "Sequence";
    case YAML::NodeType::Map:
      return "Map";
    default:
      return "Unknown";
    }
  }

  /**
   * @brief 记录访问问题
   */
  void record_access_issue(const std::string &key,
                           const std::string &issue_type,
                           const std::string &message,
                           const std::string &expected = "",
                           const std::string &actual = "") const {
    if (!GlobalIssueCollector::is_enabled())
      return;

    AccessIssue issue;
    issue.path = path_.empty() ? key : (path_ + "." + key);
    issue.key = key;
    issue.issue_type = issue_type;
    issue.file = file_;
    issue.line = line_;
    issue.expected_type = expected;
    issue.actual_type = actual;
    issue.message = message;

    GlobalIssueCollector::record_issue(issue);
  }

  /**
   * @brief 记录当前节点问题
   */
  void record_current_issue(const std::string &issue_type,
                            const std::string &message,
                            const std::string &expected = "",
                            const std::string &actual = "") const {
    if (!GlobalIssueCollector::is_enabled())
      return;

    AccessIssue issue;
    issue.path = path_;
    issue.issue_type = issue_type;
    issue.file = file_;
    issue.line = line_;
    issue.expected_type = expected;
    issue.actual_type = actual;
    issue.message = message;

    GlobalIssueCollector::record_issue(issue);
  }

public:
  /**
   * @brief 默认构造函数
   */
  DebugNode() : line_(0) {}

  /**
   * @brief 从YAML::Node构造
   */
  explicit DebugNode(const YAML::Node &node, const std::string &path = "",
                     const char *file = "", int line = 0)
      : node_(node), path_(path), file_(file ? file : ""), line_(line) {}

  /**
   * @brief 拷贝构造函数
   */
  DebugNode(const DebugNode &other)
      : node_(other.node_), path_(other.path_), file_(other.file_),
        line_(other.line_) {}

  /**
   * @brief 赋值操作符
   */
  DebugNode &operator=(const DebugNode &other) {
    node_ = other.node_;
    path_ = other.path_;
    file_ = other.file_;
    line_ = other.line_;
    return *this;
  }

  /**
   * @brief 赋值操作符 - 从YAML::Node
   */
  DebugNode &operator=(const YAML::Node &node) {
    node_ = node;
    return *this;
  }

  /**
   * @brief 字符串索引操作符 - 关键的拦截点
   */
  DebugNode operator[](const std::string &key) const {
    std::string new_path = path_.empty() ? key : (path_ + "." + key);
    
    // 使用非修改性访问避免意外修改原节点
    YAML::Node child_node;
    bool key_exists = false;
    
    if (node_.IsMap()) {
      // 对于Map类型，安全地检查键是否存在
      for (auto it = node_.begin(); it != node_.end(); ++it) {
        if (it->first.as<std::string>() == key) {
          child_node = it->second;
          key_exists = true;
          break;
        }
      }
    } else if (node_.IsSequence()) {
      // 对于序列类型，检查是否为数字索引
      try {
        size_t index = std::stoul(key);
        if (index < node_.size()) {
          child_node = node_[index];
          key_exists = true;
        }
      } catch (...) {
        // 非数字索引，忽略
      }
    }
    
    if (!key_exists) {
      // 创建一个未定义的节点
      child_node = YAML::Node(YAML::NodeType::Undefined);
    }
    
    DebugNode result(child_node, new_path, file_.c_str(), line_);

    // 检查节点是否存在
    if (!key_exists || !child_node.IsDefined()) {
      result.record_access_issue(key, "undefined",
                                 "访问了不存在的配置节点: " + key);
    }

    return result;
  }

  /**
   * @brief 整数索引操作符
   */
  DebugNode operator[](int index) const {
    std::string new_path = path_ + "[" + std::to_string(index) + "]";
    
    // 使用安全的序列访问
    YAML::Node child_node;
    bool index_valid = false;
    
    if (node_.IsSequence() && index >= 0 && index < static_cast<int>(node_.size())) {
      child_node = node_[index];
      index_valid = true;
    } else {
      // 创建一个未定义的节点
      child_node = YAML::Node(YAML::NodeType::Undefined);
    }
    
    DebugNode result(child_node, new_path, file_.c_str(), line_);

    // 检查序列访问的有效性
    if (!node_.IsSequence()) {
      result.record_access_issue(std::to_string(index), "type_mismatch",
                                 "尝试对非序列节点使用索引访问", "Sequence",
                                 node_type_name(node_.Type()));
    } else if (!index_valid) {
      result.record_access_issue(
          std::to_string(index), "out_of_range",
          "索引超出范围 (size=" + std::to_string(node_.size()) +
              ", index=" + std::to_string(index) + ")");
    }

    return result;
  }

  /**
   * @brief 类型转换模板 - 另一个关键拦截点
   */
  template <typename T> T as() const {
    try {
      if (!node_.IsDefined()) {
        record_current_issue("undefined_conversion", "尝试转换未定义的节点",
                             get_type_name<T>(), "Undefined");
        throw YAML::InvalidNode();
      }

      return node_.as<T>();
    } catch (const YAML::BadConversion &e) {
      record_current_issue("conversion_failed",
                           "类型转换失败: " + std::string(e.what()),
                           get_type_name<T>(), node_type_name(node_.Type()));
      throw;
    } catch (const YAML::InvalidNode &e) {
      record_current_issue("invalid_node",
                           "无效节点访问: " + std::string(e.what()));
      throw;
    }
  }

  /**
   * @brief 带默认值的类型转换
   */
  template <typename T> T as(const T &fallback) const {
    try {
      if (!node_.IsDefined()) {
        record_current_issue("undefined_with_fallback",
                             "节点未定义，使用默认值: " + to_string(fallback));
        return fallback;
      }
      return node_.as<T>();
    } catch (const YAML::Exception &) {
      record_current_issue("conversion_failed_with_fallback",
                           "类型转换失败，使用默认值: " + to_string(fallback));
      return fallback;
    }
  }

  // 代理YAML::Node的标准方法
  bool IsDefined() const { return node_.IsDefined(); }
  bool IsNull() const { return node_.IsNull(); }
  bool IsScalar() const { return node_.IsScalar(); }
  bool IsSequence() const { return node_.IsSequence(); }
  bool IsMap() const { return node_.IsMap(); }
  YAML::NodeType::value Type() const { return node_.Type(); }
  std::size_t size() const { return node_.size(); }

  /**
   * @brief 布尔转换操作符
   */
  explicit operator bool() const { return node_.IsDefined(); }

  /**
   * @brief 获取原始YAML::Node (必要时使用)
   */
  const YAML::Node &raw() const { return node_; }

  /**
   * @brief 获取当前路径
   */
  const std::string &get_path() const { return path_; }

  /**
   * @brief 设置调试信息
   */
  DebugNode with_debug_info(const char *file, int line) const {
    return DebugNode(node_, path_, file, line);
  }

  //==========================================================================
  // 迭代器支持
  //==========================================================================

  class iterator {
  private:
    YAML::Node::iterator it_;
    std::string path_;
    std::string file_;
    int line_;

  public:
    iterator(YAML::Node::iterator it, const std::string &path, const char *file,
             int line)
        : it_(it), path_(path), file_(file ? file : ""), line_(line) {}

    iterator &operator++() {
      ++it_;
      return *this;
    }
    iterator operator++(int) {
      iterator tmp = *this;
      ++it_;
      return tmp;
    }

    bool operator==(const iterator &other) const { return it_ == other.it_; }
    bool operator!=(const iterator &other) const { return it_ != other.it_; }

    std::pair<DebugNode, DebugNode> operator*() const {
      auto pair = *it_;
      std::string key_str = pair.first.as<std::string>();
      std::string new_path = path_.empty() ? key_str : (path_ + "." + key_str);
      return std::make_pair(
          DebugNode(pair.first, key_str, file_.c_str(), line_),
          DebugNode(pair.second, new_path, file_.c_str(), line_));
    }
  };

  class const_iterator {
  private:
    YAML::Node::const_iterator it_;
    std::string path_;
    std::string file_;
    int line_;

  public:
    const_iterator(YAML::Node::const_iterator it, const std::string &path,
                   const char *file, int line)
        : it_(it), path_(path), file_(file ? file : ""), line_(line) {}

    const_iterator &operator++() {
      ++it_;
      return *this;
    }
    const_iterator operator++(int) {
      const_iterator tmp = *this;
      ++it_;
      return tmp;
    }

    bool operator==(const const_iterator &other) const {
      return it_ == other.it_;
    }
    bool operator!=(const const_iterator &other) const {
      return it_ != other.it_;
    }

    std::pair<DebugNode, DebugNode> operator*() const {
      auto pair = *it_;
      std::string key_str = pair.first.as<std::string>();
      std::string new_path = path_.empty() ? key_str : (path_ + "." + key_str);
      return std::make_pair(
          DebugNode(pair.first, key_str, file_.c_str(), line_),
          DebugNode(pair.second, new_path, file_.c_str(), line_));
    }
  };

  iterator begin() {
    return iterator(node_.begin(), path_, file_.c_str(), line_);
  }

  iterator end() { return iterator(node_.end(), path_, file_.c_str(), line_); }

  const_iterator begin() const {
    return const_iterator(node_.begin(), path_, file_.c_str(), line_);
  }

  const_iterator end() const {
    return const_iterator(node_.end(), path_, file_.c_str(), line_);
  }

private:
  /**
   * @brief 获取类型名称
   */
  template <typename T> std::string get_type_name() const {
    return typeid(T).name();
  }

  /**
   * @brief 通用转字符串函数
   */
  template <typename T> std::string to_string(const T &value) const {
    std::ostringstream oss;
    oss << value;
    return oss.str();
  }
};

//==============================================================================
// 便捷函数
//==============================================================================

/**
 * @brief 创建调试节点，自动记录调用位置
 */
#define YAML_DEBUG_NODE(yaml_node)                                             \
  YamlDebug::DebugNode((yaml_node), "root", __FILE__, __LINE__)

/**
 * @brief 加载YAML文件并创建调试节点
 */
inline DebugNode LoadFile(const std::string &filename) {
  try {
    YAML::Node node = YAML::LoadFile(filename);
    return DebugNode(node, "root", __FILE__, __LINE__);
  } catch (const YAML::Exception &e) {
    AccessIssue issue("root", "load_failed",
                      "文件加载失败: " + std::string(e.what()) +
                          " (file: " + filename + ")");
    GlobalIssueCollector::record_issue(issue);
    throw;
  }
}

/**
 * @brief 从字符串加载YAML并创建调试节点
 */
inline DebugNode Load(const std::string &input) {
  try {
    YAML::Node node = YAML::Load(input);
    return DebugNode(node, "root", __FILE__, __LINE__);
  } catch (const YAML::Exception &e) {
    AccessIssue issue("root", "parse_failed",
                      "YAML解析失败: " + std::string(e.what()));
    GlobalIssueCollector::record_issue(issue);
    throw;
  }
}

} // namespace YamlDebug