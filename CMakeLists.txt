cmake_minimum_required(VERSION 3.10)

project(lvgl_template_v8.3)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR})
SET(CMAKE_CXX_FLAGS "-O0")

SET(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/build/bin)#生成的地方

# find_package(SDL2 REQUIRED SDL2)
# 手动设置SDL2相关变量，避免使用find_package带来的路径问题
set(SDL2_INCLUDE_DIRS "C:/APP/SDL2-2.32.10/x86_64-w64-mingw32/include/SDL2")
set(SDL2_LIBRARIES "C:/APP/SDL2-2.32.10/x86_64-w64-mingw32/lib/libSDL2.a" -lwinmm -limm32 -lole32 -loleaut32 -lversion -luuid -ldinput8 -ldxguid -lsetupapi -lCfgmgr32)

include_directories(${SDL2_INCLUDE_DIRS})

file(GLOB_RECURSE INCLUDES "lv_drivers/*.h" "lvgl/*.h" "lv_conf.h" "lv_drv_conf.h")
file(GLOB_RECURSE SOURCES  "lv_drivers/*.c" "lvgl/*.c")
add_executable(main main.c mouse_cursor_icon.c ${SOURCES} ${INCLUDES})

add_compile_definitions(LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(main PRIVATE ${SDL2_LIBRARIES})
add_custom_target (run COMMAND ${EXECUTABLE_OUTPUT_PATH}/main)
