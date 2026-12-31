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
set(CMAKE_PROJECT_NAME alan-stm32)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

find_program(CCACHE_PROGRAM NAMES ccache ccache.exe
    HINTS "C:/Espressif/tools/ccache/4.12.1/ccache-4.12.1-windows-x86_64")
if(CCACHE_PROGRAM)
    set(CMAKE_C_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    set(CMAKE_CXX_COMPILER_LAUNCHER "${CCACHE_PROGRAM}")
    message(STATUS "Using ccache: ${CCACHE_PROGRAM}")
endif()

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user sources here
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_ltdc.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_ltdc_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_sdram.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_fmc.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma2d.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c_ex.c
    Drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_uart.c
    BSP/Src/app.c
    BSP/Src/bsp_fault.c
    BSP/Src/bsp_coredump.c
    Middlewares/Third_Party/CrashCatcher/CrashCatcher.c
    Middlewares/Third_Party/CrashCatcher/CrashCatcher_armv7m.S
    BSP/Src/fault_entry.S
    Middlewares/Third_Party/CmBacktrace/scan.c
    BSP/Src/clock_config.c
    BSP/Src/bsp_key.c
    BSP/Src/bsp_led.c
    BSP/Src/bsp_uart1.c
    BSP/Src/bsp_sdram.c
    BSP/Src/bsp_lcd_display.c
    BSP/Src/bsp_lcd_draw.c
    BSP/Src/screen.c
    BSP/Src/bsp_tp_i2c.c
    BSP/Src/gtxxx.c
    BSP/Src/bsp_lcd_touch.c
    BSP/Src/bsp_lvgl.c
    UI/ui.c
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined include paths
    BSP/Inc
    UI
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
    # Kept here (not in generated stm32f4xx_hal_conf.h) so CubeMX regeneration keeps them
    HAL_DMA2D_MODULE_ENABLED
    HAL_SDRAM_MODULE_ENABLED
    HAL_I2C_MODULE_ENABLED
    HAL_LTDC_MODULE_ENABLED
    HAL_UART_MODULE_ENABLED
)

# LVGL (git submodule at Middlewares/Third_Party/lvgl, shared config in UI/)
set(CMAKE_CXX_STANDARD 17)
set(LV_BUILD_CONF_DIR ${CMAKE_SOURCE_DIR}/UI CACHE PATH "" FORCE)
set(LV_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(LV_USE_FIND_PACKAGE OFF CACHE BOOL "" FORCE)
set(LV_USE_PKG_CONFIG OFF CACHE BOOL "" FORCE)
set(LV_FETCH_DEPENDENCIES OFF CACHE BOOL "" FORCE)
add_subdirectory(Middlewares/Third_Party/lvgl)

# LVGL DMA2D renderer includes the STM32 HAL register definitions.
target_include_directories(lvgl PRIVATE
    Core/Inc
    Drivers/STM32F4xx_HAL_Driver/Inc
    Drivers/STM32F4xx_HAL_Driver/Inc/Legacy
    Drivers/CMSIS/Device/ST/STM32F4xx/Include
    Drivers/CMSIS/Include
)
target_compile_definitions(lvgl PRIVATE
    USE_HAL_DRIVER
    STM32F429xx
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    lvgl

    # Add user defined libraries
)

# Host LVGL simulator, built through the root build dir's simulator target
if(EXISTS "${CMAKE_SOURCE_DIR}/Simulator/CMakeLists.txt")
    find_program(SIMULATOR_CMAKE NAMES cmake.exe
        HINTS "C:/Espressif/tools/cmake/4.0.3/bin"
        NO_DEFAULT_PATH)
    file(GLOB SIMULATOR_MINGW_BIN_DIRS
        "$ENV{LOCALAPPDATA}/Microsoft/WinGet/Packages/BrechtSanders.WinLibs.POSIX.UCRT*/mingw64/bin")
    set(SIMULATOR_SDL2_DIR "C:/Tools/SDL2/SDL2-2.32.10/x86_64-w64-mingw32")
    if(SIMULATOR_CMAKE AND SIMULATOR_MINGW_BIN_DIRS)
        list(GET SIMULATOR_MINGW_BIN_DIRS 0 SIMULATOR_MINGW_BIN)
        if(EXISTS "${SIMULATOR_MINGW_BIN}/gcc.exe"
           AND EXISTS "${SIMULATOR_MINGW_BIN}/g++.exe"
           AND EXISTS "${SIMULATOR_SDL2_DIR}/lib/cmake/SDL2/sdl2-config.cmake")
            add_custom_target(simulator
                COMMAND "${SIMULATOR_CMAKE}"
                    -S "${CMAKE_SOURCE_DIR}/Simulator"
                    -B "${CMAKE_SOURCE_DIR}/build/simulator"
                    -G Ninja
                    "-DCMAKE_BUILD_TYPE=Debug"
                    "-DCMAKE_C_COMPILER=${SIMULATOR_MINGW_BIN}/gcc.exe"
                    "-DCMAKE_CXX_COMPILER=${SIMULATOR_MINGW_BIN}/g++.exe"
                    "-DCMAKE_PREFIX_PATH=${SIMULATOR_SDL2_DIR}"
                    "-DSDL2_DIR=${SIMULATOR_SDL2_DIR}/lib/cmake/SDL2"
                COMMAND "${SIMULATOR_CMAKE}"
                    --build "${CMAKE_SOURCE_DIR}/build/simulator"
                    --parallel 8
                COMMENT "Building LVGL simulator"
                VERBATIM)
        else()
            message(WARNING "LVGL simulator target disabled: MinGW or SDL2 not found")
        endif()
    else()
        message(WARNING "LVGL simulator target disabled: host CMake or MinGW not found")
    endif()
endif()

set_source_files_properties(BSP/Src/bsp_coredump.c
    Middlewares/Third_Party/CrashCatcher/CrashCatcher.c
    Middlewares/Third_Party/CrashCatcher/CrashCatcher_armv7m.S
    PROPERTIES INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/Middlewares/Third_Party/CrashCatcher"
    COMPILE_DEFINITIONS "CRASH_CATCHER_STACK_WORD_COUNT=1024;CRASH_CATCHER_ISBKPT_SUPPORT=0")
target_link_options(${CMAKE_PROJECT_NAME} PRIVATE -Wl,--build-id=sha1)

option(CRASH_W25Q128 "Reserve last 64 KiB of V1 W25Q128 for crash records (never erase)" OFF)
if(CRASH_W25Q128)
    target_sources(${CMAKE_PROJECT_NAME} PRIVATE BSP/Src/crash_store.c BSP/Src/crash_w25q.c)
    set_property(SOURCE Core/Src/main.c APPEND PROPERTY COMPILE_DEFINITIONS CRASH_W25Q128=1)
endif()
