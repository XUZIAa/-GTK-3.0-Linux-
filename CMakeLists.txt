cmake_minimum_required(VERSION 3.10)
project(typing_practice_gui C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wall -Wextra -O2")

# 查找依赖库
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
pkg_check_modules(CAIRO REQUIRED cairo)

# 包含目录
include_directories(
    ${GTK3_INCLUDE_DIRS}
    ${CAIRO_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/src
)

# 链接目录
link_directories(
    ${GTK3_LIBRARY_DIRS}
    ${CAIRO_LIBRARY_DIRS}
)

# 添加编译定义
add_definitions(
    ${GTK3_CFLAGS_OTHER}
)

# 源文件
set(SOURCES
    src/main_gtk.c
    src/ui_gtk.c
    src/game.c
    src/database.c
    src/words.c
    src/achievements.c
)

# 生成可执行文件
add_executable(typing_practice_gui ${SOURCES})

# 链接库
target_link_libraries(typing_practice_gui
    ${GTK3_LIBRARIES}
    ${CAIRO_LIBRARIES}
    pthread
    m
)

# 安装规则
install(TARGETS typing_practice_gui DESTINATION bin)

# 打印配置信息
message(STATUS "GTK3 include dirs: ${GTK3_INCLUDE_DIRS}")
message(STATUS "GTK3 libraries: ${GTK3_LIBRARIES}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
