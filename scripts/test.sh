#!/bin/bash
# YAML Debug Library - 测试运行脚本
# 自动化测试和示例运行

set -e

# 默认配置
TEST_TYPE="all"
BUILD_DIR="build"
VERBOSE=false
CLEANUP=false
GENERATE_REPORT=false

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
CYAN='\033[0;36m'
NC='\033[0m'

print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  YAML Debug Library - 测试脚本${NC}"
    echo -e "${BLUE}========================================${NC}"
}

print_status() {
    echo -e "${GREEN}[INFO]${NC} $1"
}

print_warning() {
    echo -e "${YELLOW}[WARN]${NC} $1"
}

print_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

print_test_result() {
    if [ "$2" = "PASS" ]; then
        echo -e "${GREEN}[PASS]${NC} $1"
    elif [ "$2" = "FAIL" ]; then
        echo -e "${RED}[FAIL]${NC} $1"
    elif [ "$2" = "SKIP" ]; then
        echo -e "${YELLOW}[SKIP]${NC} $1"
    else
        echo -e "${CYAN}[INFO]${NC} $1"
    fi
}

print_usage() {
    cat << 'EOF'
用法: ./scripts/test.sh [OPTIONS]

运行YAML Debug Library测试套件和示例程序

选项:
  -h, --help              显示此帮助信息
  -t, --type TYPE         测试类型: unit|examples|integration|all [默认: all]
  -b, --build-dir DIR     构建目录 [默认: build]
  -v, --verbose           详细输出模式
  -c, --cleanup           测试后清理临时文件
  -r, --report            生成测试报告
  --no-build              跳过构建步骤

测试类型说明:
  unit           运行单元测试 (如果可用)
  examples       运行所有示例程序
  integration    运行集成测试
  all            运行所有测试

示例:
  ./scripts/test.sh                           # 运行所有测试
  ./scripts/test.sh --type examples           # 仅运行示例
  ./scripts/test.sh --verbose --report        # 详细模式并生成报告
  ./scripts/test.sh --cleanup                 # 测试后清理
EOF
}

parse_arguments() {
    while [[ $# -gt 0 ]]; do
        case $1 in
            -h|--help)
                print_usage
                exit 0
                ;;
            -t|--type)
                TEST_TYPE="$2"
                case $TEST_TYPE in
                    unit|examples|integration|all)
                        ;;
                    *)
                        print_error "无效的测试类型: $TEST_TYPE"
                        print_usage
                        exit 1
                        ;;
                esac
                shift 2
                ;;
            -b|--build-dir)
                BUILD_DIR="$2"
                shift 2
                ;;
            -v|--verbose)
                VERBOSE=true
                shift
                ;;
            -c|--cleanup)
                CLEANUP=true
                shift
                ;;
            -r|--report)
                GENERATE_REPORT=true
                shift
                ;;
            --no-build)
                NO_BUILD=true
                shift
                ;;
            *)
                print_error "未知选项: $1"
                print_usage
                exit 1
                ;;
        esac
    done
}

setup_test_environment() {
    print_status "设置测试环境..."
    
    # 检查项目根目录
    if [ ! -f "CMakeLists.txt" ]; then
        print_error "请在项目根目录运行此脚本"
        exit 1
    fi
    
    # 创建测试报告目录
    if [ "$GENERATE_REPORT" = true ]; then
        mkdir -p "test_reports"
        TEST_REPORT_FILE="test_reports/test_report_$(date +%Y%m%d_%H%M%S).txt"
        echo "YAML Debug Library 测试报告" > "$TEST_REPORT_FILE"
        echo "生成时间: $(date)" >> "$TEST_REPORT_FILE"
        echo "==============================" >> "$TEST_REPORT_FILE"
        echo "" >> "$TEST_REPORT_FILE"
    fi
    
    # 构建项目 (如果需要)
    if [ "$NO_BUILD" != true ]; then
        print_status "构建项目..."
        if [ ! -d "$BUILD_DIR" ]; then
            print_status "运行构建脚本..."
            ./scripts/build.sh Release ON ON OFF
        else
            print_status "使用现有构建目录"
        fi
    fi
}

log_test_result() {
    local test_name="$1"
    local result="$2"
    local details="$3"
    
    if [ "$GENERATE_REPORT" = true ]; then
        echo "测试: $test_name" >> "$TEST_REPORT_FILE"
        echo "结果: $result" >> "$TEST_REPORT_FILE"
        if [ -n "$details" ]; then
            echo "详情: $details" >> "$TEST_REPORT_FILE"
        fi
        echo "" >> "$TEST_REPORT_FILE"
    fi
}

run_unit_tests() {
    print_status "运行单元测试..."
    
    if [ ! -f "$BUILD_DIR/Makefile" ]; then
        print_test_result "单元测试" "SKIP" "构建文件不存在"
        log_test_result "单元测试" "SKIP" "构建文件不存在"
        return
    fi
    
    cd "$BUILD_DIR"
    
    if make help 2>/dev/null | grep -q "test"; then
        if make test; then
            print_test_result "单元测试" "PASS"
            log_test_result "单元测试" "PASS" ""
        else
            print_test_result "单元测试" "FAIL"
            log_test_result "单元测试" "FAIL" "make test 执行失败"
        fi
    else
        print_test_result "单元测试" "SKIP" "未启用测试构建"
        log_test_result "单元测试" "SKIP" "未启用测试构建"
    fi
    
    cd ..
}

run_example_test() {
    local example_name="$1"
    local example_path="$BUILD_DIR/examples/$example_name"
    local timeout="${2:-30}"
    
    print_status "测试示例: $example_name"
    
    if [ ! -f "$example_path" ]; then
        print_test_result "$example_name" "SKIP" "可执行文件不存在"
        log_test_result "$example_name" "SKIP" "可执行文件不存在"
        return 1
    fi
    
    # 切换到示例目录
    cd "$BUILD_DIR/examples"
    
    # 设置输出捕获
    local output_file="/tmp/yaml_debug_test_$example_name.log"
    local error_file="/tmp/yaml_debug_test_$example_name.err"
    
    # 运行示例程序
    if [ "$VERBOSE" = true ]; then
        print_status "运行命令: ./$example_name"
    fi
    
    if timeout "$timeout" ./"$example_name" > "$output_file" 2> "$error_file"; then
        local exit_code=$?
        
        # 检查输出内容
        if grep -q "问题报告" "$output_file" || grep -q "Debug Library" "$output_file"; then
            print_test_result "$example_name" "PASS"
            log_test_result "$example_name" "PASS" "程序正常执行并输出调试信息"
        else
            print_test_result "$example_name" "PASS" "执行成功但无调试输出"
            log_test_result "$example_name" "PASS" "执行成功但无调试输出"
        fi
        
        if [ "$VERBOSE" = true ]; then
            echo "--- 输出 ---"
            cat "$output_file"
            echo "--- 结束 ---"
        fi
        
    else
        local exit_code=$?
        print_test_result "$example_name" "FAIL" "退出码: $exit_code"
        
        if [ "$VERBOSE" = true ]; then
            echo "--- 错误输出 ---"
            cat "$error_file"
            echo "--- 结束 ---"
        fi
        
        log_test_result "$example_name" "FAIL" "退出码: $exit_code, 错误: $(cat "$error_file" | head -3)"
    fi
    
    # 清理输出文件
    rm -f "$output_file" "$error_file"
    cd ../..
}

run_examples() {
    print_status "运行示例程序..."
    
    local examples=("basic_usage" "monitoring" "schema_validation")
    local passed=0
    local total=0
    
    for example in "${examples[@]}"; do
        total=$((total + 1))
        if run_example_test "$example"; then
            passed=$((passed + 1))
        fi
        echo ""
    done
    
    print_status "示例测试完成: $passed/$total 通过"
    
    if [ "$GENERATE_REPORT" = true ]; then
        echo "示例测试汇总: $passed/$total 通过" >> "$TEST_REPORT_FILE"
        echo "" >> "$TEST_REPORT_FILE"
    fi
}

run_integration_tests() {
    print_status "运行集成测试..."
    
    # 测试1: 检查头文件包含
    print_status "测试: 头文件包含检查"
    local temp_cpp="/tmp/yaml_debug_include_test.cpp"
    
    cat > "$temp_cpp" << 'EOF'
#include "yaml_debug.h"
#include "yaml_scanner.h"
#include "yaml_integration.h"
#include <iostream>

int main() {
    std::cout << "Headers included successfully" << std::endl;
    return 0;
}
EOF
    
    if g++ -std=c++17 -I./include "$temp_cpp" -o "/tmp/yaml_debug_include_test" $(pkg-config --libs yaml-cpp) 2>/dev/null; then
        if /tmp/yaml_debug_include_test >/dev/null 2>&1; then
            print_test_result "头文件包含" "PASS"
            log_test_result "头文件包含" "PASS" ""
        else
            print_test_result "头文件包含" "FAIL" "编译成功但运行失败"
            log_test_result "头文件包含" "FAIL" "编译成功但运行失败"
        fi
    else
        print_test_result "头文件包含" "FAIL" "编译失败"
        log_test_result "头文件包含" "FAIL" "编译失败"
    fi
    
    rm -f "$temp_cpp" "/tmp/yaml_debug_include_test"
    
    # 测试2: CMake集成测试
    print_status "测试: CMake集成"
    local temp_dir="/tmp/yaml_debug_cmake_test"
    
    mkdir -p "$temp_dir"
    
    cat > "$temp_dir/CMakeLists.txt" << 'EOF'
cmake_minimum_required(VERSION 3.10)
project(test)

set(CMAKE_CXX_STANDARD 17)

add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/yaml_debug_lib" yaml_debug)

add_executable(test main.cpp)
target_link_libraries(test PRIVATE yaml_debug::yaml_debug)
EOF
    
    cat > "$temp_dir/main.cpp" << 'EOF'
#include "yaml_debug.h"
#include <iostream>

int main() {
    std::cout << "CMake integration test passed" << std::endl;
    return 0;
}
EOF
    
    # 创建符号链接
    ln -sf "$(pwd)" "$temp_dir/yaml_debug_lib"
    
    cd "$temp_dir"
    if cmake . >/dev/null 2>&1 && make >/dev/null 2>&1; then
        if ./test >/dev/null 2>&1; then
            print_test_result "CMake集成" "PASS"
            log_test_result "CMake集成" "PASS" ""
        else
            print_test_result "CMake集成" "FAIL" "构建成功但运行失败"
            log_test_result "CMake集成" "FAIL" "构建成功但运行失败"
        fi
    else
        print_test_result "CMake集成" "FAIL" "构建失败"
        log_test_result "CMake集成" "FAIL" "构建失败"
    fi
    
    cd - >/dev/null
    rm -rf "$temp_dir"
    
    # 测试3: API兼容性测试
    print_status "测试: API兼容性"
    run_api_compatibility_test
}

run_api_compatibility_test() {
    local temp_cpp="/tmp/yaml_debug_api_test.cpp"
    
    cat > "$temp_cpp" << 'EOF'
#include "yaml_integration.h"
#include <iostream>
#include <fstream>

int main() {
    // 创建测试配置
    std::ofstream config_file("test_api.yaml");
    config_file << "test:\n  key: value\n  number: 42\n";
    config_file.close();
    
    try {
        // 测试基本API
        YAML_START_SESSION("API Test");
        auto config = YamlDebug::LoadFile("test_api.yaml");
        
        std::string value = config["test"]["key"].as<std::string>();
        int number = config["test"]["number"].as<int>();
        
        // 测试错误检测
        auto missing = config["test"]["missing"].as<std::string>("default");
        
        YAML_END_SESSION();
        
        std::cout << "API compatibility test passed" << std::endl;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "API test failed: " << e.what() << std::endl;
        return 1;
    }
}
EOF
    
    if g++ -std=c++17 -I./include "$temp_cpp" -o "/tmp/yaml_debug_api_test" $(pkg-config --libs yaml-cpp) 2>/dev/null; then
        if /tmp/yaml_debug_api_test >/dev/null 2>&1; then
            print_test_result "API兼容性" "PASS"
            log_test_result "API兼容性" "PASS" ""
        else
            print_test_result "API兼容性" "FAIL" "编译成功但运行失败"
            log_test_result "API兼容性" "FAIL" "编译成功但运行失败"
        fi
    else
        print_test_result "API兼容性" "FAIL" "编译失败"
        log_test_result "API兼容性" "FAIL" "编译失败"
    fi
    
    rm -f "$temp_cpp" "/tmp/yaml_debug_api_test" "test_api.yaml"
}

cleanup_test_files() {
    if [ "$CLEANUP" = true ]; then
        print_status "清理测试文件..."
        
        # 清理示例生成的文件 (在项目根目录)
        rm -f test_config.yaml
        rm -f webapp_config.yaml
        rm -f valid_config.yaml
        rm -f invalid_config.yaml
        rm -f partial_config.yaml
        rm -f custom_config.yaml
        rm -f integration_test_config.yaml
        rm -f test_api.yaml
        
        # 清理构建目录中的示例文件
        rm -f "$BUILD_DIR/examples"/*.yaml
        rm -f "$BUILD_DIR/examples"/test_*.yaml
        rm -f "$BUILD_DIR/examples"/*.log
        
        # 清理临时文件
        rm -f /tmp/yaml_debug_*
        
        print_status "清理完成"
    fi
}

generate_summary() {
    print_status "测试总结"
    echo ""
    
    if [ "$GENERATE_REPORT" = true ]; then
        echo "==============================" >> "$TEST_REPORT_FILE"
        echo "测试完成时间: $(date)" >> "$TEST_REPORT_FILE"
        
        print_status "测试报告已生成: $TEST_REPORT_FILE"
        echo ""
        
        # 显示报告摘要
        echo -e "${CYAN}测试报告摘要:${NC}"
        grep -E "(PASS|FAIL|SKIP)" "$TEST_REPORT_FILE" | sort | uniq -c || true
    fi
    
    echo -e "${GREEN}测试脚本执行完成！${NC}"
}

# 主函数
main() {
    parse_arguments "$@"
    print_header
    
    print_status "测试配置:"
    echo "  测试类型: $TEST_TYPE"
    echo "  构建目录: $BUILD_DIR"
    echo "  详细模式: $([ "$VERBOSE" = true ] && echo "是" || echo "否")"
    echo "  生成报告: $([ "$GENERATE_REPORT" = true ] && echo "是" || echo "否")"
    echo "  清理文件: $([ "$CLEANUP" = true ] && echo "是" || echo "否")"
    echo ""
    
    setup_test_environment
    
    case $TEST_TYPE in
        unit)
            run_unit_tests
            ;;
        examples)
            run_examples
            ;;
        integration)
            run_integration_tests
            ;;
        all)
            run_unit_tests
            echo ""
            run_examples
            echo ""
            run_integration_tests
            ;;
    esac
    
    echo ""
    cleanup_test_files
    generate_summary
}

# 执行主函数
main "$@"