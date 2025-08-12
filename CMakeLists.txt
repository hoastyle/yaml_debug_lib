# YAML Debug Library CMake Configuration
# A framework-level YAML-CPP debugging and validation library
# Version 1.0.0

cmake_minimum_required(VERSION 3.10)

# 项目配置
project(yaml_debug_lib
    VERSION 1.0.0
    DESCRIPTION "Framework-level YAML-CPP debugging and validation library"
    LANGUAGES CXX
)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 编译选项
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Wpedantic")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -O0")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O3 -DNDEBUG")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /W4")
    set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2 /DNDEBUG")
endif()

# 构建选项
option(YAML_DEBUG_BUILD_EXAMPLES "Build example programs" ON)
option(YAML_DEBUG_BUILD_TESTS "Build test programs" OFF)
option(YAML_DEBUG_INSTALL "Install yaml-debug library" ON)
option(YAML_DEBUG_ENABLE_STACKTRACE "Enable stack trace support (requires boost)" OFF)

# 查找依赖
find_package(yaml-cpp REQUIRED)

# 检查是否在yaml-cpp项目内
if(EXISTS "${CMAKE_SOURCE_DIR}/../yaml-cpp/CMakeLists.txt")
    message(STATUS "Detected yaml-cpp parent project")
    set(YAML_DEBUG_IN_YAMLCPP_PROJECT ON)
else()
    set(YAML_DEBUG_IN_YAMLCPP_PROJECT OFF)
endif()

# 如果启用了栈跟踪支持，查找Boost库
if(YAML_DEBUG_ENABLE_STACKTRACE)
    find_package(Boost COMPONENTS stacktrace_basic stacktrace_backtrace)
    if(Boost_FOUND)
        message(STATUS "Boost stacktrace support enabled")
        add_definitions(-DYAML_DEBUG_HAS_STACKTRACE)
    else()
        message(WARNING "Boost not found, disabling stacktrace support")
        set(YAML_DEBUG_ENABLE_STACKTRACE OFF)
    endif()
endif()

# 头文件库 (Header-only library)
add_library(yaml_debug INTERFACE)
add_library(yaml_debug::yaml_debug ALIAS yaml_debug)

# 设置包含目录
target_include_directories(yaml_debug INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

# 链接依赖
target_link_libraries(yaml_debug INTERFACE yaml-cpp)

# 如果启用了栈跟踪支持
if(YAML_DEBUG_ENABLE_STACKTRACE AND Boost_FOUND)
    target_link_libraries(yaml_debug INTERFACE Boost::stacktrace_basic)
endif()

# 设置编译特性
target_compile_features(yaml_debug INTERFACE cxx_std_17)

# 定义预处理宏
target_compile_definitions(yaml_debug INTERFACE
    $<$<CONFIG:Debug>:YAML_DEBUG_BUILD>
    $<$<CONFIG:Release>:YAML_RELEASE_BUILD>
)

# 构建示例程序
if(YAML_DEBUG_BUILD_EXAMPLES)
    message(STATUS "Building yaml_debug examples")

    # 基本用法示例
    add_executable(basic_usage examples/basic_usage.cpp)
    target_link_libraries(basic_usage PRIVATE yaml_debug::yaml_debug)
    target_compile_definitions(basic_usage PRIVATE YAML_GLOBAL_DEBUG_MODE)

    # 运行时监控示例
    add_executable(monitoring examples/monitoring.cpp)
    target_link_libraries(monitoring PRIVATE yaml_debug::yaml_debug)

    # 配置模式验证示例
    add_executable(schema_validation examples/schema_validation.cpp)
    target_link_libraries(schema_validation PRIVATE yaml_debug::yaml_debug)

    # 设置示例程序的输出目录
    set_target_properties(basic_usage monitoring schema_validation
        PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/examples"
    )

    # 如果是在yaml-cpp项目内，设置相对路径
    if(YAML_DEBUG_IN_YAMLCPP_PROJECT)
        target_compile_definitions(basic_usage PRIVATE
            YAML_DEBUG_RELATIVE_PATH="../yaml_debug_lib/include/")
        target_compile_definitions(monitoring PRIVATE
            YAML_DEBUG_RELATIVE_PATH="../yaml_debug_lib/include/")
        target_compile_definitions(schema_validation PRIVATE
            YAML_DEBUG_RELATIVE_PATH="../yaml_debug_lib/include/")
    endif()
endif()

# 测试程序 (如果启用)
if(YAML_DEBUG_BUILD_TESTS)
    enable_testing()

    # 检查测试文件是否存在
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/integration_test.cpp")
        # 集成测试程序
        add_executable(integration_test tests/integration_test.cpp)
        target_link_libraries(integration_test PRIVATE yaml_debug::yaml_debug)
        
        # 添加到CTest
        add_test(NAME integration_test COMMAND integration_test)
        
        # 设置测试工作目录
        set_tests_properties(integration_test PROPERTIES
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        )
        
        message(STATUS "Building yaml_debug integration tests")
    else()
        message(WARNING "测试文件 tests/integration_test.cpp 不存在，跳过测试构建")
    endif()

    # 添加示例程序作为测试 (如果构建了示例)
    if(YAML_DEBUG_BUILD_EXAMPLES)
        add_test(NAME example_basic_usage 
                 COMMAND basic_usage
                 WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/examples)
        
        add_test(NAME example_monitoring 
                 COMMAND monitoring
                 WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/examples)
        
        add_test(NAME example_schema_validation 
                 COMMAND schema_validation
                 WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/examples)
        
        message(STATUS "Added example programs as tests")
    endif()
    
    message(STATUS "Building yaml_debug tests")
endif()

# 安装配置
if(YAML_DEBUG_INSTALL)
    include(CMakePackageConfigHelpers)
    include(GNUInstallDirs)

    # 安装头文件
    install(DIRECTORY include/
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        FILES_MATCHING PATTERN "*.h"
    )

    # 安装目标
    install(TARGETS yaml_debug
        EXPORT yaml_debug_targets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    # 导出目标
    install(EXPORT yaml_debug_targets
        FILE yaml_debug_targets.cmake
        NAMESPACE yaml_debug::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yaml_debug
    )

    # 创建配置文件
    configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/yaml_debug_config.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/yaml_debug_config.cmake"
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yaml_debug
    )

    # 创建版本文件
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/yaml_debug_config_version.cmake"
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY AnyNewerVersion
    )

    # 安装配置文件
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/yaml_debug_config.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/yaml_debug_config_version.cmake"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/yaml_debug
    )

    # 安装示例程序（可选）
    if(YAML_DEBUG_BUILD_EXAMPLES)
        install(TARGETS basic_usage monitoring schema_validation
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}/yaml_debug_examples
        )

        # 安装示例源代码
        install(DIRECTORY examples/
            DESTINATION ${CMAKE_INSTALL_DOCDIR}/examples
            FILES_MATCHING PATTERN "*.cpp"
        )
    endif()
endif()

# 创建 cmake 配置模板目录
file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# 显示构建信息
message(STATUS "========================================")
message(STATUS "YAML Debug Library Configuration:")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Install: ${YAML_DEBUG_INSTALL}")
message(STATUS "  Build examples: ${YAML_DEBUG_BUILD_EXAMPLES}")
message(STATUS "  Build tests: ${YAML_DEBUG_BUILD_TESTS}")
message(STATUS "  Stacktrace support: ${YAML_DEBUG_ENABLE_STACKTRACE}")
if(YAML_DEBUG_IN_YAMLCPP_PROJECT)
    message(STATUS "  Context: Part of yaml-cpp project")
else()
    message(STATUS "  Context: Standalone project")
endif()
message(STATUS "========================================")

# 添加自定义目标用于代码格式化
find_program(CLANG_FORMAT_EXECUTABLE clang-format)
if(CLANG_FORMAT_EXECUTABLE)
    file(GLOB_RECURSE ALL_SOURCE_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/*.cpp"
    )

    add_custom_target(yaml_debug_format
        COMMAND ${CLANG_FORMAT_EXECUTABLE} -i -style=file ${ALL_SOURCE_FILES}
        COMMENT "Formatting source code with clang-format"
        VERBATIM
    )
endif()

# 添加自定义目标用于清理生成的测试文件
add_custom_target(yaml_debug_clean_examples
    COMMAND ${CMAKE_COMMAND} -E remove -f
        test_config.yaml
        webapp_config.yaml
        valid_config.yaml
        invalid_config.yaml
        partial_config.yaml
        custom_config.yaml
    WORKING_DIRECTORY ${CMAKE_BINARY_DIR}/examples
    COMMENT "Cleaning example-generated YAML files"
)

# CPack 配置 (用于创建安装包)
if(YAML_DEBUG_INSTALL)
    set(CPACK_PACKAGE_NAME "yaml_debug_lib")
    set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
    set(CPACK_PACKAGE_DESCRIPTION_SUMMARY ${PROJECT_DESCRIPTION})
    set(CPACK_PACKAGE_VENDOR "YAML Debug Library")
    set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
    set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")

    # 根据平台设置包格式
    if(WIN32)
        set(CPACK_GENERATOR "ZIP;NSIS")
    elseif(APPLE)
        set(CPACK_GENERATOR "TGZ;DragNDrop")
    else()
        set(CPACK_GENERATOR "TGZ;DEB;RPM")
    endif()

    include(CPack)
endif()

# 集成到父项目的辅助宏
macro(yaml_debug_add_to_target target_name)
    target_link_libraries(${target_name} PRIVATE yaml_debug::yaml_debug)

    # 可选择性启用全局调试模式
    if(YAML_DEBUG_GLOBAL_MODE)
        target_compile_definitions(${target_name} PRIVATE YAML_GLOBAL_DEBUG_MODE)
    endif()
endmacro()

# 打印使用说明
if(YAML_DEBUG_BUILD_EXAMPLES)
    message(STATUS "")
    message(STATUS "To run examples after build:")
    message(STATUS "  cd ${CMAKE_BINARY_DIR}/examples")
    message(STATUS "  ./basic_usage")
    message(STATUS "  ./monitoring")
    message(STATUS "  ./schema_validation")
    message(STATUS "")
endif()