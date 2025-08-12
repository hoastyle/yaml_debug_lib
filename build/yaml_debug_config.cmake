# YAML Debug Library CMake配置文件模板
# 用于find_package(yaml_debug)


####### Expanded from @PACKAGE_INIT@ by configure_package_config_file() #######
####### Any changes to this file will be overwritten by the next CMake run ####
####### The input file was yaml_debug_config.cmake.in                            ########

get_filename_component(PACKAGE_PREFIX_DIR "${CMAKE_CURRENT_LIST_DIR}/../../../" ABSOLUTE)

macro(set_and_check _var _file)
  set(${_var} "${_file}")
  if(NOT EXISTS "${_file}")
    message(FATAL_ERROR "File or directory ${_file} referenced by variable ${_var} does not exist !")
  endif()
endmacro()

macro(check_required_components _NAME)
  foreach(comp ${${_NAME}_FIND_COMPONENTS})
    if(NOT ${_NAME}_${comp}_FOUND)
      if(${_NAME}_FIND_REQUIRED_${comp})
        set(${_NAME}_FOUND FALSE)
      endif()
    endif()
  endforeach()
endmacro()

####################################################################################

# 检查依赖
include(CMakeFindDependencyMacro)

# yaml-cpp 是必需的依赖
find_dependency(yaml-cpp REQUIRED)

# 可选的 Boost stacktrace 支持
if(OFF)
    find_dependency(Boost COMPONENTS stacktrace_basic)
endif()

# 包含目标文件
include("${CMAKE_CURRENT_LIST_DIR}/yaml_debug_targets.cmake")

# 设置发现标志
set(yaml_debug_FOUND TRUE)

# 提供使用信息
if(NOT TARGET yaml_debug::yaml_debug)
    message(FATAL_ERROR "yaml_debug::yaml_debug target not found")
endif()

# 检查版本兼容性
check_required_components(yaml_debug)

# 设置变量供用户使用
get_target_property(yaml_debug_INCLUDE_DIRS yaml_debug::yaml_debug INTERFACE_INCLUDE_DIRECTORIES)
set(yaml_debug_LIBRARIES yaml_debug::yaml_debug)

# 提供便捷宏给用户使用
if(NOT COMMAND yaml_debug_add_to_target)
    macro(yaml_debug_add_to_target target_name)
        target_link_libraries(${target_name} PRIVATE yaml_debug::yaml_debug)

        # 可选择性启用全局调试模式
        if(YAML_DEBUG_GLOBAL_MODE)
            target_compile_definitions(${target_name} PRIVATE YAML_GLOBAL_DEBUG_MODE)
        endif()
    endmacro()
endif()

message(STATUS "Found yaml_debug: ${CMAKE_CURRENT_LIST_DIR} (version 1.0.0)")
