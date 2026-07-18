# Qt Mouse Clicker

[![Platform](https://img.shields.io/badge/platform-Windows-0078D4)](https://www.microsoft.com/windows/)
[![Qt](https://img.shields.io/badge/Qt-6.8%2B-41CD52)](https://www.qt.io/)
[![C++](https://img.shields.io/badge/C%2B%2B-17-00599C)](https://isocpp.org/)
[![License](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)

一款基于 Qt Widgets 的 Windows 鼠标连点、录制与界面标注工具。

![程序界面](release-screen.png)

## 功能

- 支持鼠标左键、右键和中键连续点击
- 支持自定义点击间隔、点击次数或无限点击
- 支持多个固定点位，并按列表顺序循环点击
- 通过拖动准星快速获取屏幕坐标
- 录制鼠标移动、按键和滚轮操作并按原始时序回放
- 支持自定义回放速度、重复次数或无限循环
- 支持自定义全局快捷键，默认使用 `F6`、`F7`、`F8`
- 可在任意页面添加文字和本地图片
- 文字支持字体、字号、颜色、横排和竖排
- 文字和图片支持拖动、缩放、置顶、置底及自动保存

## 环境要求

- Windows 10/11 x64
- Qt 6.8 或更高版本，MSVC 2022 x64 套件
- CMake 3.21 或更高版本
- 支持 C++17 的 MSVC 编译器
- Ninja（推荐）或 Visual Studio CMake 生成器

## 从源码构建

在 Visual Studio 2022 Developer PowerShell 中执行：

```powershell
cmake -S . -B build -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64

cmake --build build --parallel
```

Qt 安装路径不同的情况下，请修改 `CMAKE_PREFIX_PATH`。

## 打包运行库

```powershell
New-Item -ItemType Directory -Force dist | Out-Null
Copy-Item build\MouseClicker.exe dist\MouseClicker.exe
C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe `
  --release --compiler-runtime dist\MouseClicker.exe
```

将 `dist` 目录压缩后上传至 GitHub Releases。构建目录和发布二进制默认不会提交到 Git 仓库。

## 使用说明

完整操作流程、图层编辑、快捷键和故障排查请查看 [操作手册](操作手册.md)。

## 数据保存

点击点位、快捷键以及文字/图片布局通过 Qt `QSettings` 保存在当前 Windows 用户配置中。鼠标录制内容仅保存在内存中，退出程序后会清除。

## 注意事项

- 请仅在你有权操作的软件和环境中使用本程序。
- 极短点击间隔可能造成目标程序或系统响应变慢，请先从较大的间隔开始测试。
- 普通权限程序无法向管理员权限窗口发送输入；需要操作此类窗口时，请以管理员身份运行本程序。
- 自动化操作可能产生不可逆结果，正式运行前建议在安全窗口中测试点位和快捷键。

## License

本项目采用 [MIT License](LICENSE)。
