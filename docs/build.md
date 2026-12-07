# 构建与打包

本文说明如何从源码构建、测试、安装和打包 PeViewer。仓库提供了
`CMakePresets.json`，推荐直接使用其中的预设，命令行和 CI 使用同一套配置。

## 环境要求

| 组件 | 要求 |
| --- | --- |
| 操作系统 | Windows 10 / 11 x64（当前主要支持平台） |
| CMake | 3.25 及以上（`CMakePresets.json` 版本为 6） |
| 编译器 | Visual Studio 2019 或 2022，MSVC x64，支持 C++17 |
| 构建工具 | Ninja |
| Qt | 5.15.2 MSVC 2019 64-bit |
| Git | 支持子模块 |

Qt 安装需要包含以下组件和内容：

- Qt Core、Gui、Widgets
- Qt Svg（SARibbon 依赖）
- Qt LinguistTools（`lupdate` / `lrelease`）
- Qt 私有头文件（QWindowKit 需要，通常位于
  `include/QtGui/5.15.2/QtGui/private`）

第三方库不通过包管理器获取：

- `3rdpty/SARibbon`：Git 子模块，版本 v2.9.6。
- QWindowKit：SARibbon 的嵌套子模块，构建为静态库。
- `3rdpty/Zydis`：Git 子模块，版本 v4.1.1，构建为静态库，用于反汇编视图。
  Zydis 只启用 decoder / formatter，关闭 encoder、示例、工具和测试。
- Zycore：Zydis 的嵌套子模块（`3rdpty/Zydis/dependencies/zycore`），版本 v1.5.2。

因此首次克隆必须递归初始化子模块。

## 获取源码

```powershell
git clone --recursive https://github.com/ldoublej/PeViewer.git
cd PeViewer
```

如果已经普通克隆，补初始化子模块：

```powershell
git submodule update --init --recursive
```

`--recursive` 不能省略，否则 SARibbon 内的 QWindowKit 不会被拉取，配置阶段会报：

```text
QWindowKit is required. Run git submodule update --init --recursive.
```

## 准备编译环境

### 1. 打开 x64 开发者终端

使用以下任意一种终端，确保 MSVC 环境变量已设置：

- Visual Studio 的 “x64 Native Tools Command Prompt”
- Visual Studio 的 “Developer PowerShell”
- 已执行过 `vcvars64.bat` 的普通终端

### 2. 设置 Qt 路径

`CMakePresets.json` 通过环境变量 `QTDIR` 查找 Qt：

```powershell
$env:QTDIR = "C:\Qt\5.15.2\msvc2019_64"
```

`QTDIR` 应指向 Qt 套件根目录（其中包含 `bin`、`include`、`lib`），不是
`C:\Qt`，也不是 `bin` 目录。可以在配置前检查：

```powershell
Test-Path "$env:QTDIR\bin\qmake.exe"
```

### 3. 确保 Ninja 可用

```powershell
ninja --version
```

如果提示找不到命令，可安装 Ninja 并把其目录加入 `PATH`，例如：

```powershell
winget install Ninja-build.Ninja
```

重新打开终端后再验证一次。

## 使用 CMake 预设构建

仓库中的预设：

| 预设 | 类型 | 说明 |
| --- | --- | --- |
| `Debug-x64` | configure | Debug 构建，`BUILD_TESTING=OFF`，输出到 `out/build/debug` |
| `Release-x64` | configure | Release 构建，`BUILD_TESTING=ON`，输出到 `out/build/release` |
| `Release-x64` | build | 构建 Release |
| `Release-x64-install` | build | 构建并安装 Release |
| `Release-x64` | test | 以 offscreen 模式运行 Release 测试 |
| `Release-x64` | package | 使用 CPack 生成 ZIP |
| `release` | workflow | 配置、构建、测试、安装、打包的完整流程 |

### Debug 构建

```powershell
cmake --preset Debug-x64
cmake --build out/build/debug
```

生成的可执行文件：

```text
out/build/debug/src/peviewer/peviewer.exe
```

Debug 预设默认关闭测试。如需运行测试，重新配置并打开 `BUILD_TESTING`：

```powershell
cmake --preset Debug-x64 -DBUILD_TESTING=ON
cmake --build out/build/debug
ctest --test-dir out/build/debug --output-on-failure
```

### Release 构建

```powershell
cmake --preset Release-x64
cmake --build --preset Release-x64
```

生成的可执行文件：

```text
out/build/release/src/peviewer/peviewer.exe
```

直接运行构建目录中的程序时，需要确保 Qt 的 `bin` 目录在 `PATH` 中，
例如：

```powershell
$env:PATH = "$env:QTDIR\bin;$env:PATH"
.\out\build\release\src\peviewer\peviewer.exe
```

## 运行测试

Release 预设已启用测试：

```powershell
ctest --preset Release-x64
```

测试预设会：

- 设置 `QT_QPA_PLATFORM=offscreen`，界面测试不需要真实桌面。
- 把 `TEMP` / `TMP` 指向 `out/tmp`，避免受限环境下系统临时目录不可写。
- 测试失败时输出完整日志。

测试可执行文件和 Qt 运行库由 CMake 在构建后自动部署到测试程序旁边，
因此不依赖 `PATH` 中的 Qt。

## 安装

安装会把程序复制到安装前缀，并在 Windows 上调用 `windeployqt` 部署 Qt 运行库：

```powershell
cmake --build --preset Release-x64-install
```

默认安装目录：

```text
out/install/release/
```

可以临时指定其他安装前缀：

```powershell
cmake --install out/build/release --prefix D:\PeViewer
```

安装后的目录可以直接运行和分发给其他机器。

## 打包

使用 CPack 生成 ZIP：

```powershell
cpack --preset Release-x64
```

输出目录：

```text
out/build/release/package/
```

文件名由 `CMakeLists.txt` 中的 CPack 配置决定，形如：

```text
PeViewer-1.0.0-Windows-AMD64.zip
```

版本号来自根 `CMakeLists.txt` 的 `project(... VERSION ...)`。

## 一条命令完成发布构建

CI 使用的完整流程也可以通过 workflow 预设本地执行：

```powershell
cmake --workflow --preset release
```

该预设依次执行：

1. 配置 `Release-x64`
2. 构建 Release
3. 运行 Release 测试
4. 构建并安装 Release
5. 使用 CPack 打包

产物位置：

- 可执行文件：`out/build/release/src/peviewer/peviewer.exe`
- 安装目录：`out/install/release`
- ZIP 包：`out/build/release/package/*.zip`

## 在 IDE 中使用

### Visual Studio / VS Code

1. 用 “打开文件夹” 打开仓库根目录。
2. VS Code 安装 CMake Tools 扩展；Visual Studio 直接打开 CMake 项目。
3. 选择 `Debug-x64` 或 `Release-x64` 预设。
4. 配置前确保 IDE 进程能读到 `QTDIR` 和 Ninja 的 `PATH`（必要时重启 IDE）。

### Qt Creator

1. 打开根目录 `CMakeLists.txt`。
2. 选择 Qt 5.15.2 MSVC 2019 64-bit 套件。
3. 初始配置参数可加入 `-DCMAKE_PREFIX_PATH=<QTDIR>`，或设置 `QTDIR` 环境变量。
4. 选择 Debug / Release 配置后构建。

## 清理构建产物

构建输出都在 `out/` 下，可以直接删除：

```powershell
Remove-Item -Recurse -Force out
```

## 常见问题

### 找不到 Qt

确认 `QTDIR` 指向 Qt 套件根目录，并且是在配置之前设置。CMake 会缓存
`CMAKE_PREFIX_PATH`，修改 `QTDIR` 后建议删除 `out/build/<preset>` 重新配置。

### 找不到 windeployqt

通常说明 `QTDIR` 指向了非 Windows 套件或路径不正确。安装步骤要求
`windeployqt.exe` 位于 `$env:QTDIR\bin`。

### 子模块缺失或 QWindowKit 报错

```powershell
git submodule update --init --recursive
```

然后删除对应构建目录重新配置。

### 编译因警告失败

项目对自身代码启用了 `/WX`（警告视为错误）。请修复警告，而不是在本地
临时关闭该选项，以保证与 CI 行为一致。

### Qt 私有头文件缺失

QWindowKit 需要 Qt 私有头文件。重新运行 Qt 安装器，确认安装了完整的
Qt 5.15.2 MSVC 2019 64-bit 组件；私有头文件通常位于
`include/QtGui/5.15.2/QtGui/private`。

### 测试无法创建临时文件

测试预设已将临时目录指向 `out/tmp`。如果手动运行测试程序，请自行设置
`TEMP` / `TMP`，或使用 `ctest --preset Release-x64`。
