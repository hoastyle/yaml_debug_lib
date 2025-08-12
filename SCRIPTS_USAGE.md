# YAML Debug Library - 脚本使用指南

本文档详细说明如何使用自动化脚本简化yaml_debug_lib的使用流程。

## 📁 脚本概览

```
scripts/
├── build.sh      # 构建脚本 - 自动化编译过程
├── install.sh    # 安装脚本 - 系统安装和配置
├── integrate.sh  # 集成脚本 - 集成到现有项目
└── test.sh       # 测试脚本 - 运行测试和示例
```

## 🚀 快速上手

### 第一次使用

```bash
# 1. 克隆或进入项目目录
cd yaml_debug_lib

# 2. 构建项目
./scripts/build.sh

# 3. 运行测试验证
./scripts/test.sh

# 4. （可选）安装到系统
sudo ./scripts/install.sh
```

### 集成到现有项目

```bash
# 集成到你的C++项目
./scripts/integrate.sh /path/to/your/cpp/project

# 然后在你的项目中构建
cd /path/to/your/cpp/project
mkdir build && cd build
cmake ..
make
```

## 📖 详细使用说明

### 🔨 构建脚本 (build.sh)

#### 基本用法
```bash
./scripts/build.sh [BUILD_TYPE] [BUILD_EXAMPLES] [BUILD_TESTS] [ENABLE_STACKTRACE]
```

#### 参数说明
- `BUILD_TYPE`: 构建类型
  - `Debug` - 调试版本，包含调试信息
  - `Release` - 发布版本，优化性能 (默认)
  - `RelWithDebInfo` - 发布版本 + 调试信息
  - `MinSizeRel` - 最小体积发布版本

- `BUILD_EXAMPLES`: 是否构建示例程序
  - `ON` - 构建示例程序 (默认)
  - `OFF` - 不构建示例程序

- `BUILD_TESTS`: 是否构建测试程序
  - `ON` - 构建测试程序
  - `OFF` - 不构建测试程序 (默认)

- `ENABLE_STACKTRACE`: 是否启用栈跟踪支持
  - `ON` - 启用 (需要Boost库)
  - `OFF` - 禁用 (默认)

#### 环境变量
- `YAML_DEBUG_INSTALL_PREFIX`: 安装路径 (默认: /usr/local)
- `YAML_DEBUG_BUILD_JOBS`: 并行构建任务数 (默认: 自动检测)

#### 使用示例
```bash
# 默认构建 (Release + Examples)
./scripts/build.sh

# 调试构建，包含所有功能
./scripts/build.sh Debug ON ON ON

# 发布构建，仅库文件
./scripts/build.sh Release OFF OFF OFF

# 使用环境变量
YAML_DEBUG_BUILD_JOBS=8 ./scripts/build.sh
```

### 🧪 测试脚本 (test.sh)

#### 基本用法
```bash
./scripts/test.sh [OPTIONS]
```

#### 选项说明
- `-t, --type TYPE`: 测试类型
  - `unit` - 运行单元测试
  - `examples` - 运行示例程序
  - `integration` - 运行集成测试
  - `all` - 运行所有测试 (默认)

- `-v, --verbose`: 详细输出模式
- `-c, --cleanup`: 测试后清理临时文件
- `-r, --report`: 生成测试报告
- `--no-build`: 跳过构建步骤

#### 使用示例
```bash
# 运行所有测试
./scripts/test.sh

# 仅运行示例程序，详细模式
./scripts/test.sh --type examples --verbose

# 生成完整测试报告
./scripts/test.sh --report --cleanup

# 仅运行集成测试
./scripts/test.sh --type integration
```

#### 测试报告
生成的测试报告位于 `test_reports/` 目录，包含：
- 测试执行时间
- 每个测试的通过/失败状态
- 错误详情和输出
- 测试统计汇总

### 📦 安装脚本 (install.sh)

#### 基本用法
```bash
./scripts/install.sh [OPTIONS]
```

#### 选项说明
- `-p, --prefix PATH`: 指定安装路径 (默认: /usr/local)
- `-u, --user`: 用户安装模式 (安装到 ~/.local)
- `-f, --force`: 强制安装，覆盖现有文件
- `--system`: 系统安装模式 (默认)
- `--dry-run`: 仅显示操作，不实际安装

#### 使用示例
```bash
# 系统安装 (需要sudo)
sudo ./scripts/install.sh

# 用户安装
./scripts/install.sh --user

# 自定义路径安装
sudo ./scripts/install.sh --prefix /opt/yaml_debug

# 预览安装操作
./scripts/install.sh --dry-run

# 强制重新安装
sudo ./scripts/install.sh --force
```

#### 安装内容
安装后的目录结构：
```
${PREFIX}/
├── include/                 # 头文件
│   ├── yaml_debug.h
│   ├── yaml_scanner.h
│   └── yaml_integration.h
├── lib/cmake/yaml_debug/    # CMake配置文件
├── share/doc/yaml_debug/    # 文档
└── share/yaml_debug/        # 示例和卸载脚本
```

### 🔗 集成脚本 (integrate.sh)

#### 基本用法
```bash
./scripts/integrate.sh [OPTIONS] TARGET_PROJECT
```

#### 参数说明
- `TARGET_PROJECT`: 目标项目路径 (必须)

#### 选项说明
- `-m, --mode MODE`: 集成模式
  - `submodule` - 使用git submodule (默认)
  - `copy` - 复制源码到项目
  - `fetch` - 使用CMake FetchContent

- `--no-example`: 不创建示例代码
- `--dry-run`: 仅显示操作，不实际执行

#### 集成模式详解

##### Submodule模式 (推荐)
- 适用于git项目
- 保持代码同步更新
- 占用空间小
- 需要递归克隆

```bash
./scripts/integrate.sh --mode submodule ~/my_project
```

##### Copy模式
- 适用于任何项目类型
- 完全独立，不依赖网络
- 占用空间大
- 更新需要手动重新复制

```bash
./scripts/integrate.sh --mode copy ~/my_project
```

##### FetchContent模式
- 使用CMake内置功能
- 构建时自动下载
- 适合CI/CD环境
- 需要网络连接

```bash
./scripts/integrate.sh --mode fetch ~/my_project
```

#### 使用示例
```bash
# 默认集成到现有git项目
./scripts/integrate.sh ~/my_cpp_project

# 复制源码集成 (不使用git)
./scripts/integrate.sh --mode copy ~/legacy_project

# FetchContent集成，不创建示例
./scripts/integrate.sh --mode fetch --no-example ~/modern_project

# 预览集成操作
./scripts/integrate.sh --dry-run ~/test_project
```

#### 集成后的项目结构
```
your_project/
├── CMakeLists.txt              # 已更新，包含yaml_debug配置
├── third_party/yaml_debug/     # yaml_debug_lib源码 (submodule/copy)
├── cmake/FetchYamlDebug.cmake  # FetchContent配置 (fetch模式)
├── yaml_debug_example.cpp      # 示例代码
├── config.yaml                 # 示例配置文件
└── YAML_DEBUG_INTEGRATION.md   # 集成指南
```

## 🔄 工作流程示例

### 开发流程
```bash
# 1. 开发时构建和测试
./scripts/build.sh Debug ON ON OFF
./scripts/test.sh --verbose

# 2. 修改代码后快速验证
./scripts/test.sh --type examples --no-build

# 3. 发布前完整测试
./scripts/build.sh Release ON OFF OFF
./scripts/test.sh --report --cleanup
```

### 部署流程
```bash
# 1. 构建发布版本
./scripts/build.sh Release OFF OFF OFF

# 2. 安装到系统
sudo ./scripts/install.sh

# 3. 验证安装
./scripts/test.sh --type integration
```

### 项目集成流程
```bash
# 1. 集成到项目
./scripts/integrate.sh --mode submodule ~/my_project

# 2. 在项目中测试
cd ~/my_project
mkdir build && cd build
cmake -DENABLE_YAML_DEBUG=ON ..
make

# 3. 运行集成示例
./yaml_debug_example
```

## ⚠️ 故障排除

### 构建失败
```bash
# 检查依赖
./scripts/build.sh --help

# 清理构建目录重试
rm -rf build
./scripts/build.sh
```

### 测试失败
```bash
# 详细模式查看错误
./scripts/test.sh --verbose

# 仅运行特定测试类型
./scripts/test.sh --type integration
```

### 安装问题
```bash
# 检查权限
ls -la /usr/local/

# 使用用户安装模式
./scripts/install.sh --user

# 预览安装操作
./scripts/install.sh --dry-run
```

### 集成问题
```bash
# 检查目标项目是否是git仓库
ls -la ~/my_project/.git

# 使用copy模式避免git依赖
./scripts/integrate.sh --mode copy ~/my_project

# 预览集成操作
./scripts/integrate.sh --dry-run ~/my_project
```

## 💡 最佳实践

1. **首次使用**：先运行测试脚本验证环境
2. **开发阶段**：使用Debug构建和详细测试
3. **发布准备**：使用Release构建和完整测试
4. **项目集成**：优先使用submodule模式
5. **CI/CD**：使用fetch模式和--no-build选项
6. **问题排查**：启用verbose模式获取详细信息

## 📞 获取帮助

每个脚本都支持 `--help` 选项：

```bash
./scripts/build.sh --help
./scripts/test.sh --help
./scripts/install.sh --help
./scripts/integrate.sh --help
```