cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME MSmartFarm)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})

message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# 自定义编译优化与调试等级，解决Flash溢出
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    # 替换默认 -O0 -g3：尺寸优化+精简调试信息
    set(CMAKE_C_FLAGS_DEBUG "-Os -g -Wall -fdata-sections -ffunction-sections")
elseif (CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_C_FLAGS_RELEASE "-Os -g0 -Wall -fdata-sections -ffunction-sections")
endif()

# 全局链接优化：删除未使用代码段，进一步释放Flash
target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
        -Wl,--gc-sections
        -Wl,--print-memory-usage
)

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
        Core/App/utils.c
        Core/App/utils.h
        Core/BSP/pump/pump.h
        Core/BSP/pump/pump.c
        Core/BSP/soil_moisture/soil_moisture.h
        Core/BSP/soil_moisture/soil_moisture.c
        Core/BSP/light/light.h
        Core/BSP/light/light.c
        Core/BSP/rain/rain.h
        Core/BSP/rain/rain.c
        Core/BSP/aht20/aht20.h
        Core/BSP/aht20/aht20.c
        Core/BSP/key/key.h
        Core/BSP/key/key.c
        Core/BSP/oled/font.h
        Core/BSP/oled/font.c
        Core/BSP/oled/oled.c
        Core/BSP/oled/oled.h
        Core/BSP/knob/knob.c
        Core/BSP/knob/knob.h
        Core/App/global/FarmState.h
        Core/App/global/FarmState.c
        Core/App/global/screen.h
        Core/App/global/screen.c
        Core/App/Tasks/SensorTask.c
        Core/App/Tasks/BeepTimer.h
        Core/App/Tasks/BeepTimer.c
        Core/App/Tasks/BleTask.c
        Core/App/Tasks/ScreenTask.c
        Core/App/Tasks/InputTask.c
        Core/App/kk_rtc.h
        Core/App/kk_rtc.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
        # Add user defined include paths
        ${CMAKE_SOURCE_DIR}/Core
        ${CMAKE_SOURCE_DIR}/Core/BSP
        ${CMAKE_SOURCE_DIR}/Core/App
        ${CMAKE_SOURCE_DIR}/Core/App/Tasks
        ${CMAKE_SOURCE_DIR}/Core/Inc
        ${CMAKE_SOURCE_DIR}/Drivers
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    # Add user defined libraries
)
