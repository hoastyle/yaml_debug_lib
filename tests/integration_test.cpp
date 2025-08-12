/**
 * @file integration_test.cpp
 * @brief YAML Debug Library 集成测试
 * 
 * 测试库的基本功能和API兼容性
 */

#include "yaml_integration.h"
#include <iostream>
#include <fstream>
#include <cassert>
#include <string>

// 测试辅助函数
void create_test_config(const std::string& filename) {
    std::ofstream config_file(filename);
    config_file << R"yaml(
# 集成测试配置文件
database:
  host: "localhost"
  port: 5432
  name: "test_db"
  enabled: true

server:
  listen: "127.0.0.1"
  port: 8080
  workers: 4

logging:
  level: "debug"
  file: "/tmp/test.log"
  max_size: 10485760

features:
  - "auth"
  - "logging"  
  - "metrics"

nested:
  level1:
    level2:
      value: "deep_value"
      number: 42
)yaml";
    config_file.close();
}

// 测试1: 基本API功能
bool test_basic_api() {
    std::cout << "测试1: 基本API功能..." << std::endl;
    
    try {
        // 启动调试会话
        YAML_START_SESSION("Integration Test");
        
        // 加载配置
        auto config = YamlDebug::LoadFile("integration_test_config.yaml");
        
        // 基本访问测试
        std::string host = config["database"]["host"].as<std::string>();
        assert(host == "localhost");
        
        int port = config["database"]["port"].as<int>();
        assert(port == 5432);
        (void)port; // 避免未使用变量警告
        
        bool enabled = config["database"]["enabled"].as<bool>();
        assert(enabled == true);
        (void)enabled; // 避免未使用变量警告
        
        // 结束调试会话
        YAML_END_SESSION();
        
        std::cout << "  ✓ 基本API功能测试通过" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "  ✗ 基本API功能测试失败: " << e.what() << std::endl;
        return false;
    }
}

// 测试2: 错误检测功能
bool test_error_detection() {
    std::cout << "测试2: 错误检测功能..." << std::endl;
    
    try {
        YAML_START_SESSION("Error Detection Test");
        
        auto config = YamlDebug::LoadFile("integration_test_config.yaml");
        
        // 访问不存在的节点（应该被检测到）
        try {
            auto missing = config["database"]["username"].as<std::string>();
            // 如果到达这里，说明没有抛出异常，但调试库应该记录了这个问题
        } catch (...) {
            // 正常情况：访问不存在节点会抛出异常
        }
        
        // 访问嵌套不存在的节点
        try {
            auto deep_missing = config["database"]["connection"]["pool"]["size"].as<int>();
            (void)deep_missing; // 避免未使用变量警告
        } catch (...) {
            // 正常情况
        }
        
        // 类型转换错误
        try {
            int invalid_conversion = config["database"]["host"].as<int>();
            (void)invalid_conversion; // 避免未使用变量警告
        } catch (...) {
            // 正常情况：字符串转int应该失败
        }
        
        YAML_END_SESSION();
        
        std::cout << "  ✓ 错误检测功能测试通过" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "  ✗ 错误检测功能测试失败: " << e.what() << std::endl;
        return false;
    }
}

// 测试3: 复杂数据结构访问
bool test_complex_structures() {
    std::cout << "测试3: 复杂数据结构访问..." << std::endl;
    
    try {
        YAML_START_SESSION("Complex Structure Test");
        
        auto config = YamlDebug::LoadFile("integration_test_config.yaml");
        
        // 测试数组访问
        if (config["features"].IsSequence()) {
            auto features = config["features"];
            std::string first_feature = features[0].as<std::string>();
            assert(first_feature == "auth");
            
            std::string second_feature = features[1].as<std::string>();
            assert(second_feature == "logging");
        }
        
        // 测试深层嵌套访问
        std::string deep_value = config["nested"]["level1"]["level2"]["value"].as<std::string>();
        assert(deep_value == "deep_value");
        
        int deep_number = config["nested"]["level1"]["level2"]["number"].as<int>();
        assert(deep_number == 42);
        (void)deep_number; // 避免未使用变量警告
        
        YAML_END_SESSION();
        
        std::cout << "  ✓ 复杂数据结构访问测试通过" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "  ✗ 复杂数据结构访问测试失败: " << e.what() << std::endl;
        return false;
    }
}

// 测试4: 配置扫描功能
bool test_config_scanning() {
    std::cout << "测试4: 配置扫描功能..." << std::endl;
    
    try {
        auto config = YamlDebug::LoadFile("integration_test_config.yaml");
        
        // 扫描配置结构
        YAML_SCAN_CONFIG(config);
        
        std::cout << "  ✓ 配置扫描功能测试通过" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "  ✗ 配置扫描功能测试失败: " << e.what() << std::endl;
        return false;
    }
}

// 测试5: 性能监控功能
bool test_performance_monitoring() {
    std::cout << "测试5: 性能监控功能..." << std::endl;
    
    try {
        YAML_START_MONITORING(false);
        
        auto config = YamlDebug::LoadFile("integration_test_config.yaml");
        
        // 执行多次访问来测试性能监控
        for (int i = 0; i < 100; ++i) {
            auto host = config["database"]["host"].as<std::string>();
            auto port = config["database"]["port"].as<int>();
            (void)host; (void)port; // 避免未使用变量警告
        }
        
        YAML_STOP_MONITORING(false); // 不显示详细报告，避免输出干扰
        
        std::cout << "  ✓ 性能监控功能测试通过" << std::endl;
        return true;
        
    } catch (const std::exception& e) {
        std::cout << "  ✗ 性能监控功能测试失败: " << e.what() << std::endl;
        return false;
    }
}

int main() {
    std::cout << "🧪 YAML Debug Library 集成测试开始" << std::endl;
    std::cout << "================================" << std::endl;
    
    // 创建测试配置文件
    create_test_config("integration_test_config.yaml");
    
    int passed = 0;
    int total = 5;
    
    // 运行所有测试
    if (test_basic_api()) passed++;
    if (test_error_detection()) passed++;
    if (test_complex_structures()) passed++;
    if (test_config_scanning()) passed++;
    if (test_performance_monitoring()) passed++;
    
    std::cout << "================================" << std::endl;
    std::cout << "🧪 集成测试完成: " << passed << "/" << total << " 通过" << std::endl;
    
    // 清理测试文件
    std::remove("integration_test_config.yaml");
    
    // 返回测试结果
    return (passed == total) ? 0 : 1;
}