# Linux 打字练习软件

<div align="center">

![License](https://img.shields.io/badge/license-MIT-blue.svg)
![Platform](https://img.shields.io/badge/platform-Linux-lightgrey.svg)
![Language](https://img.shields.io/badge/language-C-orange.svg)
![GTK](https://img.shields.io/badge/GTK+-3.0-green.svg)

一个基于 GTK+ 3.0 开发的 Linux 打字练习软件，提供流畅的游戏体验和完善的成就系统。

[功能特性](#功能特性) • [快速开始](#快速开始) • [使用说明](#使用说明) • [开发文档](#开发文档)

</div>

---

## 📸 项目截图

> 注：可以在这里添加软件运行截图

## ✨ 功能特性

### 🎮 核心功能
- **打字游戏模式**：字条从右向左移动，玩家需要快速输入匹配的单词
- **三种难度等级**：简单、中等、困难，适合不同水平的用户
- **实时统计**：显示 WPM（每分钟单词数）、准确率、得分和生命值
- **粒子特效**：输入正确时触发炫酷的粒子爆炸效果

### 🏆 成就系统
- **8 种成就**：从新手到大师，激励用户持续练习
- **自动解锁**：根据游戏表现自动检测并解锁成就
- **成就追踪**：查看已解锁和未解锁的成就列表

### 📊 数据管理
- **成绩排行榜**：保存历史最佳成绩，显示前 10 名
- **数据持久化**：成绩和成就数据自动保存到本地文件
- **用户系统**：支持多用户，记录每个用户的成绩

### 🎨 界面设计
- **现代化 UI**：基于 GTK+ 3.0 的美观界面
- **主题切换**：支持亮色和暗色两种主题
- **中文支持**：完美支持中文显示和输入
- **流畅动画**：60 FPS 的流畅游戏体验

## 🚀 快速开始

### 系统要求

- **操作系统**：Linux（推荐 Ubuntu 18.04+、Fedora 30+、Debian 10+）
- **编译器**：GCC 7.0+ 或 Clang 6.0+
- **构建工具**：CMake 3.10+

### 依赖库

```bash
# Ubuntu/Debian
sudo apt-get update
sudo apt-get install build-essential cmake
sudo apt-get install libgtk-3-dev libcairo2-dev libpango1.0-dev

# Fedora/RHEL/CentOS
sudo dnf install gcc gcc-c++ cmake
sudo dnf install gtk3-devel cairo-devel pango-devel

# Arch Linux
sudo pacman -S base-devel cmake
sudo pacman -S gtk3 cairo pango
```

### 编译安装

```bash
# 1. 克隆仓库
git clone https://github.com/你的用户名/linux-typing-practice.git
cd linux-typing-practice

# 2. 创建构建目录
mkdir build
cd build

# 3. 配置和编译
cmake ..
make

# 4. 运行程序
./typing_practice_gui
```

或者使用提供的快捷脚本：

```bash
chmod +x run.sh
./run.sh
```

## 📖 使用说明

### 开始游戏

1. 启动程序后，点击主菜单的 **"开始游戏"** 按钮
2. 选择难度等级（简单/中等/困难）
3. 输入用户名
4. 游戏开始！观察从右向左移动的字条，快速输入匹配的单词

### 游戏规则

- **生命值**：初始 5 点生命值
- **得分规则**：每输入正确一个单词得 10 分
- **失败条件**：字条移出屏幕左侧会扣除 1 点生命值，生命值归零游戏结束
- **统计指标**：
  - **WPM**：每分钟正确输入的单词数
  - **准确率**：正确字符数 / 总输入字符数

### 成就系统

游戏结束后自动检查成就解锁条件：

| 成就名称 | 解锁条件 |
|---------|---------|
| 初学者 | 完成第一局游戏 |
| 速度新手 | WPM 达到 20 |
| 速度达人 | WPM 达到 40 |
| 打字高手 | WPM 达到 60 |
| 精准射手 | 准确率达到 90% |
| 完美主义者 | 准确率达到 95% |
| 百分百 | 准确率达到 100% |
| 高分选手 | 单局得分超过 500 |

### 快捷键

- **Esc**：暂停/继续游戏
- **Enter**：提交输入的单词

## 🏗️ 项目结构

```
linux-typing-practice/
├── src/                    # 源代码目录
│   ├── main_gtk.c         # 主程序入口
│   ├── game.c/h           # 游戏逻辑
│   ├── ui_gtk.c/h         # GTK+ 界面
│   ├── database.c/h       # 数据管理
│   ├── achievements.c/h   # 成就系统
│   └── words.c            # 词库管理
├── data/                   # 数据文件目录
│   └── words.txt          # 词库文件（可选）
├── CMakeLists.txt         # CMake 配置文件
├── run.sh                 # 快速运行脚本
├── README.md              # 项目说明文档
└── .gitignore             # Git 忽略文件

运行时生成：
├── build/                 # 编译输出目录
├── scores.txt             # 成绩记录
└── achievements.txt       # 成就数据
```

## 🛠️ 开发文档

### 技术栈

- **编程语言**：C (C99 标准)
- **图形界面**：GTK+ 3.0
- **2D 绘图**：Cairo Graphics
- **文字渲染**：Pango
- **多线程**：POSIX Threads (pthread)
- **构建系统**：CMake

### 架构设计

项目采用模块化设计，分为以下几个主要模块：

- **主程序模块** (`main_gtk.c`)：应用入口，菜单管理
- **游戏逻辑模块** (`game.c`)：游戏状态管理，字条移动逻辑
- **UI 界面模块** (`ui_gtk.c`)：GTK 界面，Cairo 绘图
- **数据管理模块** (`database.c`)：文件 I/O，成绩排行榜
- **成就系统模块** (`achievements.c`)：成就检测，解锁逻辑
- **词库模块** (`words.c`)：词库管理，随机选词

### 编译选项

```bash
# Debug 模式（包含调试符号）
cmake -DCMAKE_BUILD_TYPE=Debug ..
make

# Release 模式（优化编译）
cmake -DCMAKE_BUILD_TYPE=Release ..
make
```

## 🤝 贡献指南

欢迎贡献代码、报告问题或提出建议！

### 如何贡献

1. Fork 本仓库
2. 创建特性分支 (`git checkout -b feature/AmazingFeature`)
3. 提交更改 (`git commit -m 'Add some AmazingFeature'`)
4. 推送到分支 (`git push origin feature/AmazingFeature`)
5. 开启 Pull Request

### 代码规范

- 遵循 C99 标准
- 使用 4 空格缩进
- 函数和变量命名使用小写字母和下划线
- 添加必要的注释

## 📝 待办事项

- [ ] 添加音效系统
- [ ] 支持自定义词库导入
- [ ] 实现在线排行榜
- [ ] 添加更多游戏模式
- [ ] 支持多语言界面
- [ ] 添加键盘热力图统计
- [ ] 实现练习历史曲线图

## 📄 许可证

本项目采用 MIT 许可证。详见 [LICENSE](LICENSE) 文件。

## 👨‍💻 作者

- **开发者**：[你的名字]
- **邮箱**：your.email@example.com
- **GitHub**：[@你的用户名](https://github.com/你的用户名)

## 🙏 致谢

- [GTK+ Project](https://www.gtk.org/) - 提供优秀的图形界面库
- [Cairo Graphics](https://www.cairographics.org/) - 强大的 2D 绘图库
- [GNOME Project](https://www.gnome.org/) - Pango 文字渲染引擎

## 📞 联系方式

如有问题或建议，欢迎通过以下方式联系：

- 提交 [Issue](https://github.com/你的用户名/linux-typing-practice/issues)
- 发送邮件至：your.email@example.com

---

<div align="center">

**如果这个项目对你有帮助，请给个 ⭐️ Star 支持一下！**

Made with ❤️ by [你的名字]

</div>
