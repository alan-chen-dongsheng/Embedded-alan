cmake_minimum_required(VERSION 3.22)

project(lvgl_simulator C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

set(ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(UI_DIR ${ROOT_DIR}/UI)
set(LVGL_DIR ${ROOT_DIR}/Middlewares/Third_Party/lvgl)

find_package(SDL2 CONFIG REQUIRED)

set(LV_BUILD_CONF_DIR ${UI_DIR} CACHE PATH "" FORCE)
set(LV_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_BUILD_DEMOS OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_THORVG_INTERNAL OFF CACHE BOOL "" FORCE)
set(CONFIG_LV_USE_SDL ON CACHE BOOL "" FORCE)
set(LV_USE_FIND_PACKAGE ON CACHE BOOL "" FORCE)
set(LV_USE_FIND_PACKAGE_SDL2 ON CACHE BOOL "" FORCE)
set(LV_USE_PKG_CONFIG OFF CACHE BOOL "" FORCE)
set(LV_FETCH_DEPENDENCIES OFF CACHE BOOL "" FORCE)
set(LV_FETCH_SDL2 OFF CACHE BOOL "" FORCE)

add_subdirectory(${LVGL_DIR} lvgl)

target_compile_definitions(lvgl PUBLIC LV_USE_SIMULATOR=1)

add_executable(lvgl_simulator
    main.c
    ${UI_DIR}/ui.c
)

target_include_directories(lvgl_simulator PRIVATE ${UI_DIR})
target_link_libraries(lvgl_simulator PRIVATE lvgl SDL2::SDL2)

add_custom_command(TARGET lvgl_simulator POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:SDL2::SDL2>
        $<TARGET_FILE_DIR:lvgl_simulator>
)
