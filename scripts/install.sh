#!/bin/bash
# YAML Debug Library - 安装脚本
# 自动化安装过程

set -e

# 默认配置
INSTALL_PREFIX="/usr/local"
FORCE_INSTALL=false
SYSTEM_INSTALL=true
USER_INSTALL=false

# 颜色输出
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
NC='\033[0m'

print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  YAML Debug Library - 安装脚本${NC}"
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
用法: ./scripts/install.sh [OPTIONS]

选项:
  -h, --help              显示此帮助信息
  -p, --prefix PATH       指定安装路径 [默认: /usr/local]
  -u, --user              用户安装模式 (安装到 ~/.local)
  -f, --force             强制安装，覆盖现有文件
  --system                系统安装模式 [默认]
  --dry-run               仅显示将要执行的操作，不实际安装

示例:
  ./scripts/install.sh                        # 默认系统安装
  ./scripts/install.sh --user                 # 用户安装
  ./scripts/install.sh --prefix /opt/yaml     # 自定义安装路径
  ./scripts/install.sh --force                # 强制重新安装
EOF
}

parse_arguments() {
    while [[ $# -gt 0 ]]; do
        case $1 in
            -h|--help)
                print_usage
                exit 0
                ;;
            -p|--prefix)
                INSTALL_PREFIX="$2"
                shift 2
                ;;
            -u|--user)
                USER_INSTALL=true
                SYSTEM_INSTALL=false
                INSTALL_PREFIX="$HOME/.local"
                shift
                ;;
            --system)
                SYSTEM_INSTALL=true
                USER_INSTALL=false
                shift
                ;;
            -f|--force)
                FORCE_INSTALL=true
                shift
                ;;
            --dry-run)
                DRY_RUN=true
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

check_permissions() {
    if [ "$SYSTEM_INSTALL" = true ]; then
        if [ "$EUID" -ne 0 ] && [ ! -w "$INSTALL_PREFIX" ]; then
            print_error "需要管理员权限进行系统安装"
            print_status "请使用: sudo ./scripts/install.sh"
            print_status "或使用用户安装: ./scripts/install.sh --user"
            exit 1
        fi
    fi
}

check_existing_installation() {
    print_status "检查现有安装..."
    
    HEADER_PATH="$INSTALL_PREFIX/include/yaml_debug.h"
    CMAKE_PATH="$INSTALL_PREFIX/lib/cmake/yaml_debug"
    
    if [ -f "$HEADER_PATH" ] || [ -d "$CMAKE_PATH" ]; then
        if [ "$FORCE_INSTALL" = false ]; then
            print_warning "检测到现有安装:"
            [ -f "$HEADER_PATH" ] && echo "  头文件: $HEADER_PATH"
            [ -d "$CMAKE_PATH" ] && echo "  CMake配置: $CMAKE_PATH"
            echo ""
            print_warning "使用 --force 选项覆盖现有安装"
            exit 1
        else
            print_status "强制安装模式，将覆盖现有文件"
        fi
    fi
}

install_dependencies() {
    print_status "检查并安装依赖..."
    
    # 检查yaml-cpp
    if ! ldconfig -p | grep -q yaml-cpp 2>/dev/null && ! find /usr -name "*yaml-cpp*" 2>/dev/null | head -1 >/dev/null; then
        print_status "yaml-cpp 未找到，尝试自动安装..."
        
        if command -v apt-get &> /dev/null; then
            print_status "使用 apt-get 安装 yaml-cpp..."
            if [ "$DRY_RUN" != true ]; then
                sudo apt-get update && sudo apt-get install -y libyaml-cpp-dev
            else
                echo "[DRY RUN] sudo apt-get install -y libyaml-cpp-dev"
            fi
        elif command -v yum &> /dev/null; then
            print_status "使用 yum 安装 yaml-cpp..."
            if [ "$DRY_RUN" != true ]; then
                sudo yum install -y yaml-cpp-devel
            else
                echo "[DRY RUN] sudo yum install -y yaml-cpp-devel"
            fi
        elif command -v brew &> /dev/null; then
            print_status "使用 brew 安装 yaml-cpp..."
            if [ "$DRY_RUN" != true ]; then
                brew install yaml-cpp
            else
                echo "[DRY RUN] brew install yaml-cpp"
            fi
        else
            print_warning "无法自动安装 yaml-cpp，请手动安装"
        fi
    else
        print_status "yaml-cpp 已安装"
    fi
}

build_project() {
    print_status "构建项目..."
    
    if [ ! -d "build" ]; then
        print_status "运行构建脚本..."
        if [ "$DRY_RUN" != true ]; then
            ./scripts/build.sh Release OFF OFF OFF
        else
            echo "[DRY RUN] ./scripts/build.sh Release OFF OFF OFF"
        fi
    else
        print_status "使用现有构建目录"
    fi
}

install_files() {
    print_status "安装文件到 $INSTALL_PREFIX..."
    
    if [ "$DRY_RUN" = true ]; then
        echo "[DRY RUN] 将要执行的安装操作:"
        echo "  - 头文件目标位置: $INSTALL_PREFIX/include/"
        echo "  - 将安装的头文件:"
        for header_file in include/*.h; do
            if [ -f "$header_file" ]; then
                filename=$(basename "$header_file")
                echo "    * $filename"
            fi
        done
        echo "  - CMake配置: build/yaml_debug_*.cmake -> $INSTALL_PREFIX/lib/cmake/yaml_debug/"
        echo "  - 文档: README.md, LICENSE -> $INSTALL_PREFIX/share/doc/yaml_debug/"
        return
    fi
    
    # 创建目录结构
    mkdir -p "$INSTALL_PREFIX/include"
    mkdir -p "$INSTALL_PREFIX/lib/cmake/yaml_debug"
    mkdir -p "$INSTALL_PREFIX/share/doc/yaml_debug"
    mkdir -p "$INSTALL_PREFIX/share/yaml_debug/examples"
    
    # 安装头文件
    print_status "安装头文件..."
    print_status "  目标位置: $INSTALL_PREFIX/include/"
    print_status "  安装文件:"
    for header_file in include/*.h; do
        if [ -f "$header_file" ]; then
            filename=$(basename "$header_file")
            print_status "    - $filename"
            cp "$header_file" "$INSTALL_PREFIX/include/"
        fi
    done
    
    # 安装CMake配置文件
    if [ -d "build" ]; then
        print_status "安装CMake配置文件..."
        cp build/yaml_debug_config.cmake "$INSTALL_PREFIX/lib/cmake/yaml_debug/"
        cp build/yaml_debug_config_version.cmake "$INSTALL_PREFIX/lib/cmake/yaml_debug/"
        
        if [ -f "build/CMakeFiles/Export/lib/cmake/yaml_debug/yaml_debug_targets.cmake" ]; then
            cp build/CMakeFiles/Export/lib/cmake/yaml_debug/yaml_debug_targets.cmake \
               "$INSTALL_PREFIX/lib/cmake/yaml_debug/"
        fi
    fi
    
    # 安装文档
    print_status "安装文档..."
    cp README.md "$INSTALL_PREFIX/share/doc/yaml_debug/"
    cp LICENSE "$INSTALL_PREFIX/share/doc/yaml_debug/"
    
    # 安装示例
    if [ -d "examples" ]; then
        print_status "安装示例..."
        cp examples/*.cpp "$INSTALL_PREFIX/share/yaml_debug/examples/"
    fi
    
    print_status "文件安装完成"
}

setup_environment() {
    print_status "设置环境..."
    
    if [ "$USER_INSTALL" = true ]; then
        # 用户安装时设置环境变量
        PROFILE_FILE="$HOME/.bashrc"
        if [ -f "$HOME/.zshrc" ]; then
            PROFILE_FILE="$HOME/.zshrc"
        fi
        
        print_status "添加环境变量到 $PROFILE_FILE"
        
        if [ "$DRY_RUN" != true ]; then
            {
                echo ""
                echo "# YAML Debug Library"
                echo "export YAML_DEBUG_ROOT=$INSTALL_PREFIX"
                echo "export CMAKE_PREFIX_PATH=\$CMAKE_PREFIX_PATH:$INSTALL_PREFIX"
            } >> "$PROFILE_FILE"
            
            print_status "请运行以下命令使环境变量生效:"
            echo "  source $PROFILE_FILE"
        else
            echo "[DRY RUN] 将添加环境变量到 $PROFILE_FILE"
        fi
    fi
    
    # 更新动态链接库缓存
    if [ "$SYSTEM_INSTALL" = true ] && command -v ldconfig &> /dev/null; then
        if [ "$DRY_RUN" != true ]; then
            print_status "更新动态链接库缓存..."
            sudo ldconfig
        else
            echo "[DRY RUN] sudo ldconfig"
        fi
    fi
}

create_uninstall_script() {
    print_status "创建卸载脚本..."
    
    UNINSTALL_SCRIPT="$INSTALL_PREFIX/share/yaml_debug/uninstall.sh"
    
    if [ "$DRY_RUN" != true ]; then
        mkdir -p "$(dirname "$UNINSTALL_SCRIPT")"
        
        cat > "$UNINSTALL_SCRIPT" << 'UNINSTALL_EOF'
#!/bin/bash
# YAML Debug Library - 卸载脚本

INSTALL_PREFIX="$(dirname "$(dirname "$(realpath "$0")")")"

echo "卸载 YAML Debug Library..."
echo "安装路径: $INSTALL_PREFIX"

# 删除文件
rm -rf "$INSTALL_PREFIX/include/yaml_debug.h"
rm -rf "$INSTALL_PREFIX/include/yaml_scanner.h"
rm -rf "$INSTALL_PREFIX/include/yaml_integration.h"
rm -rf "$INSTALL_PREFIX/lib/cmake/yaml_debug"
rm -rf "$INSTALL_PREFIX/share/doc/yaml_debug"
rm -rf "$INSTALL_PREFIX/share/yaml_debug"

echo "卸载完成"
UNINSTALL_EOF
        
        chmod +x "$UNINSTALL_SCRIPT"
        print_status "卸载脚本已创建: $UNINSTALL_SCRIPT"
    else
        echo "[DRY RUN] 创建卸载脚本: $UNINSTALL_SCRIPT"
    fi
}

verify_installation() {
    if [ "$DRY_RUN" = true ]; then
        return
    fi
    
    print_status "验证安装..."
    
    # 检查头文件
    if [ ! -f "$INSTALL_PREFIX/include/yaml_debug.h" ]; then
        print_error "头文件安装失败"
        exit 1
    fi
    
    # 检查CMake配置
    if [ ! -f "$INSTALL_PREFIX/lib/cmake/yaml_debug/yaml_debug_config.cmake" ]; then
        print_warning "CMake配置文件未找到，可能影响项目集成"
    fi
    
    print_status "安装验证通过"
}

show_usage_info() {
    print_status "安装完成！"
    echo ""
    echo -e "${GREEN}使用方法:${NC}"
    echo ""
    echo "1. CMake项目集成:"
    echo "   find_package(yaml_debug REQUIRED)"
    echo "   target_link_libraries(your_target PRIVATE yaml_debug::yaml_debug)"
    echo ""
    echo "2. 直接使用:"
    echo "   #include <yaml_debug.h>"
    echo "   #include <yaml_integration.h>"
    echo "   #include <yaml_scanner.h>"
    echo ""
    echo "3. 已安装的头文件:"
    echo "   $INSTALL_PREFIX/include/yaml_debug.h          - 核心调试功能"
    echo "   $INSTALL_PREFIX/include/yaml_integration.h    - 便捷集成接口"
    echo "   $INSTALL_PREFIX/include/yaml_scanner.h        - 配置扫描和验证"
    echo ""
    echo "4. 示例代码位置:"
    echo "   $INSTALL_PREFIX/share/yaml_debug/examples/"
    echo ""
    echo "5. 文档位置:"
    echo "   $INSTALL_PREFIX/share/doc/yaml_debug/"
    echo ""
    if [ -f "$INSTALL_PREFIX/share/yaml_debug/uninstall.sh" ]; then
        echo "6. 卸载:"
        echo "   $INSTALL_PREFIX/share/yaml_debug/uninstall.sh"
    fi
    echo ""
}

# 主函数
main() {
    parse_arguments "$@"
    print_header
    
    print_status "安装配置:"
    echo "  安装路径: $INSTALL_PREFIX"
    echo "  安装模式: $([ "$USER_INSTALL" = true ] && echo "用户" || echo "系统")"
    echo "  强制安装: $([ "$FORCE_INSTALL" = true ] && echo "是" || echo "否")"
    [ "$DRY_RUN" = true ] && echo "  干运行模式: 是"
    echo ""
    
    # 检查是否在项目根目录
    if [ ! -f "CMakeLists.txt" ] || [ ! -f "include/yaml_debug.h" ]; then
        print_error "请在项目根目录运行此脚本"
        exit 1
    fi
    
    check_permissions
    check_existing_installation
    install_dependencies
    build_project
    install_files
    setup_environment
    create_uninstall_script
    verify_installation
    show_usage_info
    
    print_status "安装脚本执行完成！"
}

# 执行主函数
main "$@"