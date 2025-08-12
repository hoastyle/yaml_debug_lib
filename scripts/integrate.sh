#!/bin/bash
# YAML Debug Library - 项目集成脚本
# 帮助将yaml_debug_lib集成到现有项目中

set -e

# 默认配置
TARGET_PROJECT=""
INTEGRATION_MODE="submodule"
INSTALL_MODE="local"
CREATE_EXAMPLE=true

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
NC='\033[0m'

print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  YAML Debug Library - 集成脚本${NC}"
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

print_usage() {
    cat << 'EOF'
用法: ./scripts/integrate.sh [OPTIONS] TARGET_PROJECT

将 YAML Debug Library 集成到现有项目中

参数:
  TARGET_PROJECT          目标项目路径

选项:
  -h, --help              显示此帮助信息
  -m, --mode MODE         集成模式: submodule|copy|fetch [默认: submodule]
  -i, --install MODE      安装模式: local|system [默认: local]
  --no-example            不创建示例代码
  --dry-run               仅显示将要执行的操作

集成模式说明:
  submodule    使用 git submodule 添加到项目
  copy         直接复制源码到项目目录
  fetch        使用 CMake FetchContent 获取

示例:
  ./scripts/integrate.sh /path/to/my/project                    # 默认子模块集成
  ./scripts/integrate.sh --mode copy ~/my_cpp_project           # 复制源码集成
  ./scripts/integrate.sh --mode fetch --no-example ~/project   # FetchContent集成
EOF
}

parse_arguments() {
    while [[ $# -gt 0 ]]; do
        case $1 in
            -h|--help)
                print_usage
                exit 0
                ;;
            -m|--mode)
                INTEGRATION_MODE="$2"
                case $INTEGRATION_MODE in
                    submodule|copy|fetch)
                        ;;
                    *)
                        print_error "无效的集成模式: $INTEGRATION_MODE"
                        print_usage
                        exit 1
                        ;;
                esac
                shift 2
                ;;
            -i|--install)
                INSTALL_MODE="$2"
                shift 2
                ;;
            --no-example)
                CREATE_EXAMPLE=false
                shift
                ;;
            --dry-run)
                DRY_RUN=true
                shift
                ;;
            -*)
                print_error "未知选项: $1"
                print_usage
                exit 1
                ;;
            *)
                TARGET_PROJECT="$1"
                shift
                ;;
        esac
    done

    if [ -z "$TARGET_PROJECT" ]; then
        print_error "请指定目标项目路径"
        print_usage
        exit 1
    fi
}

validate_target_project() {
    print_status "验证目标项目..."
    
    TARGET_PROJECT=$(realpath "$TARGET_PROJECT")
    
    if [ ! -d "$TARGET_PROJECT" ]; then
        print_error "目标项目目录不存在: $TARGET_PROJECT"
        exit 1
    fi
    
    if [ ! -f "$TARGET_PROJECT/CMakeLists.txt" ]; then
        print_warning "目标项目中未找到 CMakeLists.txt"
        print_status "将创建基本的 CMakeLists.txt 文件"
    fi
    
    # 检查是否是git仓库
    if [ "$INTEGRATION_MODE" = "submodule" ]; then
        if [ ! -d "$TARGET_PROJECT/.git" ]; then
            print_error "子模块集成模式需要目标项目是git仓库"
            exit 1
        fi
    fi
}

integrate_submodule() {
    print_status "使用git submodule集成..."
    
    cd "$TARGET_PROJECT"
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] git submodule add https://github.com/your-org/yaml-debug-lib.git third_party/yaml_debug"
        return
    fi
    
    # 创建third_party目录
    mkdir -p third_party
    
    # 添加submodule (使用本地路径作为示例)
    YAML_DEBUG_PATH=$(dirname "$(realpath "$0")")/../..
    git submodule add "$YAML_DEBUG_PATH" third_party/yaml_debug
    
    print_status "Git submodule 添加完成"
}

integrate_copy() {
    print_status "复制源码集成..."
    
    DEST_DIR="$TARGET_PROJECT/third_party/yaml_debug"
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] cp -r $(pwd) $DEST_DIR"
        return
    fi
    
    mkdir -p "$(dirname "$DEST_DIR")"
    
    # 复制源码，排除构建文件和git信息
    rsync -av --exclude='.git' --exclude='build' --exclude='*.o' \
          --exclude='*.a' --exclude='*.so' \
          "$(pwd)/" "$DEST_DIR/"
    
    print_status "源码复制完成"
}

create_cmake_fetchcontent() {
    print_status "创建CMake FetchContent配置..."
    
    FETCH_CMAKE="$TARGET_PROJECT/cmake/FetchYamlDebug.cmake"
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] 创建 $FETCH_CMAKE"
        return
    fi
    
    mkdir -p "$(dirname "$FETCH_CMAKE")"
    
    cat > "$FETCH_CMAKE" << 'EOF'
# YAML Debug Library FetchContent 配置
include(FetchContent)

FetchContent_Declare(
    yaml_debug
    GIT_REPOSITORY https://github.com/your-org/yaml-debug-lib.git
    GIT_TAG        main
)

FetchContent_MakeAvailable(yaml_debug)

# 创建便利函数
function(add_yaml_debug_to_target target_name)
    target_link_libraries(${target_name} PRIVATE yaml_debug::yaml_debug)
    
    # 可选择性启用全局调试模式
    option(YAML_DEBUG_GLOBAL_MODE "Enable global YAML debug mode" OFF)
    if(YAML_DEBUG_GLOBAL_MODE)
        target_compile_definitions(${target_name} PRIVATE YAML_GLOBAL_DEBUG_MODE)
    endif()
endfunction()
EOF
    
    print_status "FetchContent 配置创建完成"
}

update_cmake_lists() {
    print_status "更新 CMakeLists.txt..."
    
    CMAKE_FILE="$TARGET_PROJECT/CMakeLists.txt"
    
    if [ ! -f "$CMAKE_FILE" ]; then
        create_basic_cmake_file
        return
    fi
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] 更新 $CMAKE_FILE"
        return
    fi
    
    # 备份原文件
    cp "$CMAKE_FILE" "$CMAKE_FILE.backup"
    
    # 根据集成模式添加相应配置
    case $INTEGRATION_MODE in
        submodule|copy)
            if ! grep -q "add_subdirectory.*yaml_debug" "$CMAKE_FILE"; then
                echo "" >> "$CMAKE_FILE"
                echo "# YAML Debug Library" >> "$CMAKE_FILE"
                echo "add_subdirectory(third_party/yaml_debug)" >> "$CMAKE_FILE"
                echo "" >> "$CMAKE_FILE"
                echo "# Helper function to add YAML debug support to targets" >> "$CMAKE_FILE"
                echo "function(add_yaml_debug_to_target target_name)" >> "$CMAKE_FILE"
                echo "    target_link_libraries(\${target_name} PRIVATE yaml_debug::yaml_debug)" >> "$CMAKE_FILE"
                echo "endfunction()" >> "$CMAKE_FILE"
            fi
            ;;
        fetch)
            if ! grep -q "FetchYamlDebug" "$CMAKE_FILE"; then
                echo "" >> "$CMAKE_FILE"
                echo "# YAML Debug Library" >> "$CMAKE_FILE"
                echo "include(cmake/FetchYamlDebug.cmake)" >> "$CMAKE_FILE"
            fi
            ;;
    esac
    
    print_status "CMakeLists.txt 更新完成"
    print_status "备份文件: $CMAKE_FILE.backup"
}

create_basic_cmake_file() {
    print_status "创建基本的 CMakeLists.txt..."
    
    CMAKE_FILE="$TARGET_PROJECT/CMakeLists.txt"
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] 创建 $CMAKE_FILE"
        return
    fi
    
    cat > "$CMAKE_FILE" << 'EOF'
cmake_minimum_required(VERSION 3.10)

project(MyProject
    VERSION 1.0.0
    DESCRIPTION "My C++ Project with YAML Debug"
    LANGUAGES CXX
)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# YAML Debug Library
add_subdirectory(third_party/yaml_debug)

# 你的可执行文件
add_executable(main main.cpp)

# 链接YAML Debug Library
target_link_libraries(main PRIVATE yaml_debug::yaml_debug)

# 可选：启用全局调试模式
option(ENABLE_YAML_DEBUG "Enable YAML debug mode" ON)
if(ENABLE_YAML_DEBUG)
    target_compile_definitions(main PRIVATE YAML_GLOBAL_DEBUG_MODE)
endif()
EOF
    
    print_status "基本 CMakeLists.txt 创建完成"
}

create_example_code() {
    if [ "$CREATE_EXAMPLE" = false ]; then
        return
    fi
    
    print_status "创建示例代码..."
    
    EXAMPLE_FILE="$TARGET_PROJECT/yaml_debug_example.cpp"
    
    if [ -f "$EXAMPLE_FILE" ] && [ "$DRY_RUN" != true ]; then
        print_warning "示例文件已存在: $EXAMPLE_FILE"
        return
    fi
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] 创建 $EXAMPLE_FILE"
        return
    fi
    
    cat > "$EXAMPLE_FILE" << 'EOF'
/**
 * YAML Debug Library 集成示例
 * 展示如何在项目中使用yaml_debug_lib
 */

#include <iostream>
#include <string>

// 引入YAML Debug Library
#include "yaml_integration.h"

int main() {
    std::cout << "YAML Debug Library 集成示例" << std::endl;
    
    try {
        // 启动调试会话
        YAML_START_SESSION("Example App Config");
        
        // 加载配置文件 (使用调试版本)
        auto config = YamlDebug::LoadFile("config.yaml");
        
        // 访问配置 - 所有问题会被自动记录
        std::string host = config["database"]["host"].as<std::string>();
        int port = config["database"]["port"].as<int>();
        
        std::cout << "数据库配置:" << std::endl;
        std::cout << "  Host: " << host << std::endl;
        std::cout << "  Port: " << port << std::endl;
        
        // 访问可能不存在的配置 (演示错误检测)
        auto user = config["database"]["username"].as<std::string>("default");
        std::cout << "  User: " << user << std::endl;
        
        // 结束调试会话 - 自动显示问题报告
        YAML_END_SESSION();
        
    } catch (const std::exception& e) {
        std::cerr << "错误: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
EOF
    
    print_status "示例代码创建完成: $EXAMPLE_FILE"
}

create_sample_config() {
    if [ "$CREATE_EXAMPLE" = false ]; then
        return
    fi
    
    print_status "创建示例配置文件..."
    
    CONFIG_FILE="$TARGET_PROJECT/config.yaml"
    
    if [ -f "$CONFIG_FILE" ] && [ "$DRY_RUN" != true ]; then
        print_warning "配置文件已存在: $CONFIG_FILE"
        return
    fi
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] 创建 $CONFIG_FILE"
        return
    fi
    
    cat > "$CONFIG_FILE" << 'EOF'
# 示例配置文件
database:
  host: "localhost"
  port: 5432
  name: "myapp_db"
  # 注意: 故意缺少 username 字段来测试错误检测

server:
  listen: "0.0.0.0"
  port: 8080
  workers: 4

logging:
  level: "info"
  file: "/var/log/myapp.log"
EOF
    
    print_status "示例配置文件创建完成: $CONFIG_FILE"
}

create_integration_guide() {
    print_status "创建集成指南..."
    
    GUIDE_FILE="$TARGET_PROJECT/YAML_DEBUG_INTEGRATION.md"
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] 创建 $GUIDE_FILE"
        return
    fi
    
    cat > "$GUIDE_FILE" << EOF
# YAML Debug Library 集成指南

本项目已集成 YAML Debug Library，用于调试和验证YAML配置访问。

## 集成方式

- **集成模式**: $INTEGRATION_MODE
- **安装模式**: $INSTALL_MODE
- **项目路径**: $TARGET_PROJECT

## 编译项目

\`\`\`bash
mkdir build && cd build
cmake .. -DENABLE_YAML_DEBUG=ON
make
\`\`\`

## 使用方法

### 基本用法

\`\`\`cpp
#include "yaml_integration.h"

int main() {
    // 启动调试会话
    YAML_START_SESSION("My App Config");
    
    // 使用调试版本加载配置
    auto config = YamlDebug::LoadFile("config.yaml");
    
    // 正常访问配置
    std::string host = config["database"]["host"].as<std::string>();
    
    // 会话结束时自动显示问题报告
    YAML_END_SESSION();
    
    return 0;
}
\`\`\`

### CMake集成

在你的CMakeLists.txt中:

\`\`\`cmake
# 链接YAML Debug Library
target_link_libraries(your_target PRIVATE yaml_debug::yaml_debug)

# 可选：启用全局调试模式
target_compile_definitions(your_target PRIVATE YAML_GLOBAL_DEBUG_MODE)
\`\`\`

## 运行示例

\`\`\`bash
# 编译示例
mkdir build && cd build
cmake ..
make

# 运行示例
./yaml_debug_example
\`\`\`

## 功能特性

- ✅ 自动检测未定义的配置节点访问
- ✅ 自动检测类型转换错误
- ✅ 精确定位问题源码位置
- ✅ 生成详细的问题报告
- ✅ 零侵入集成，最小代码改动

## 问题排除

### 编译错误

如果遇到编译错误，检查：
1. yaml-cpp是否正确安装
2. CMake版本是否 >= 3.10
3. C++标准是否设置为C++17

### 运行时错误

1. 确保配置文件路径正确
2. 检查YAML文件语法是否正确
3. 查看调试输出定位具体问题

## 更多信息

详细文档请参考：
- third_party/yaml_debug/README.md
- third_party/yaml_debug/examples/
EOF
    
    print_status "集成指南创建完成: $GUIDE_FILE"
}

show_integration_summary() {
    print_status "集成完成！"
    echo ""
    echo -e "${GREEN}集成摘要:${NC}"
    echo "  目标项目: $TARGET_PROJECT"
    echo "  集成模式: $INTEGRATION_MODE"
    echo "  安装模式: $INSTALL_MODE"
    echo ""
    
    echo -e "${GREEN}下一步操作:${NC}"
    echo ""
    echo "1. 进入项目目录:"
    echo "   cd $TARGET_PROJECT"
    echo ""
    echo "2. 编译项目:"
    echo "   mkdir build && cd build"
    echo "   cmake .."
    echo "   make"
    echo ""
    
    if [ "$CREATE_EXAMPLE" = true ]; then
        echo "3. 运行示例:"
        echo "   ./yaml_debug_example"
        echo ""
    fi
    
    echo "4. 查看集成指南:"
    echo "   cat YAML_DEBUG_INTEGRATION.md"
    echo ""
    
    case $INTEGRATION_MODE in
        submodule)
            echo -e "${YELLOW}注意: 使用子模块集成，其他开发者需要运行:${NC}"
            echo "   git submodule update --init --recursive"
            ;;
        fetch)
            echo -e "${YELLOW}注意: FetchContent会在构建时自动下载依赖${NC}"
            ;;
    esac
}

# 主函数
main() {
    parse_arguments "$@"
    print_header
    
    print_status "集成配置:"
    echo "  目标项目: $TARGET_PROJECT"
    echo "  集成模式: $INTEGRATION_MODE"
    echo "  创建示例: $([ "$CREATE_EXAMPLE" = true ] && echo "是" || echo "否")"
    [ "$DRY_RUN" = true ] && echo "  干运行模式: 是"
    echo ""
    
    validate_target_project
    
    case $INTEGRATION_MODE in
        submodule)
            integrate_submodule
            ;;
        copy)
            integrate_copy
            ;;
        fetch)
            create_cmake_fetchcontent
            ;;
    esac
    
    update_cmake_lists
    create_example_code
    create_sample_config
    create_integration_guide
    show_integration_summary
    
    print_status "集成脚本执行完成！"
}

# 执行主函数
main "$@"