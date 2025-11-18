#!/bin/bash
# 一键编译并运行GUI版本

cd /mnt/hgfs/ubuntushared

echo " 编译中..."

# 确保build目录存在
if [ ! -d "build" ]; then
    mkdir build
fi

cd build

# 运行CMake配置（只在需要时显示输出）
if [ ! -f "Makefile" ]; then
    echo "  配置CMake..."
    cmake ..
else
    cmake .. > /dev/null 2>&1
fi

# 编译
make -j$(nproc)

if [ $? -eq 0 ]; then
    echo " 编译成功！"
    echo " 启动游戏..."
    echo ""
    ./typing_practice_gui
else
    echo " 编译失败"
    exit 1
fi
