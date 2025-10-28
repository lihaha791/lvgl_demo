cmake_minimum_required(VERSION 3.10)

project(lvgl_template_v8.3)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

INCLUDE_DIRECTORIES(${PROJECT_SOURCE_DIR})
SET(CMAKE_CXX_FLAGS "-O0")

SET(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/build/bin)#生成的地方

find_package(SDL2 REQUIRED SDL2)
include_directories(${SDL2_INCLUDE_DIRS})

file(GLOB_RECURSE INCLUDES "lv_drivers/*.h" "lvgl/*.h" "lv_conf.h" "lv_drv_conf.h")
file(GLOB_RECURSE SOURCES  "lv_drivers/*.c" "lvgl/*.c")
add_executable(main main.c mouse_cursor_icon.c ${SOURCES} ${INCLUDES})

add_compile_definitions(LV_CONF_INCLUDE_SIMPLE)
target_link_libraries(main PRIVATE SDL2 )
add_custom_target (run COMMAND ${EXECUTABLE_OUTPUT_PATH}/main)

set(SRC_FILE "C:/Program Files/Tool_Chains/mingw64/x86_64-w64-mingw32/bin/SDL2.dll")  #源文件完整路径
if(EXISTS "${EXECUTABLE_OUTPUT_PATH}/SDL2.dll")
    message(STATUS "SDL2.dll 文件存在")
else()
    message(STATUS "SDL2.dll 文件不存在")
    file(COPY "${SRC_FILE}" DESTINATION "${EXECUTABLE_OUTPUT_PATH}")# 拷贝SDL2.dll 文件到 bin目录下
endif()
