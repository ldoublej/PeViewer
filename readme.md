# PeViewer

PeViewer 是一个基于 Qt Widgets 的 Windows PE 文件查看器，用于以只读方式分析
PE32 / PE32+ 可执行文件（EXE、DLL）。界面使用 SARibbon + QWindowKit，
支持多文档、Ribbon 页签和中英文即时切换。

## 功能

- 解析 DOS 头、NT 头（COFF 文件头、可选头）、数据目录和节表。
- 展示导入表（按名称或序号导入，保留 INT / IAT 信息）和导出表
  （普通函数、转发项、别名、仅按序号导出）。
- 展示基址重定位等目录信息。
- 递归构建 DLL 依赖树：支持 API Set、KnownDLLs、系统目录、工作目录和 PATH
  搜索，区分 32/64 位，展示共享依赖、循环依赖以及解析失败原因。
- 多文档查看：每个文档对应独立的 Editor 和 Ribbon 页签，标题栏下拉框可切换、
  搜索已打开文档。
- 中文 / English 界面，切换后立即生效并自动保存语言选择。
- 只读解析，不加载、不执行被分析的程序或 DLL。

当前实现只支持小端平台，整数和 UTF-16 代码单元按本机布局直接读取。
解析器仅处理文件布局的 PE 镜像，不模拟 Windows 加载器的全部接纳规则。

## 快速开始

环境要求：Windows x64、CMake 3.25+、Ninja、支持 C++17 的 MSVC
（Visual Studio 2019/2022）、Qt 5.15.2 MSVC 2019 64-bit（含 Widgets、Svg、
LinguistTools 和 QWindowKit 需要的 Qt 私有头文件）。

```powershell
# 1. 获取源码及递归子模块（SARibbon 会再拉取 QWindowKit）
git clone --recursive https://github.com/ldoublej/PeViewer.git
cd PeViewer

# 已克隆但未初始化子模块时
git submodule update --init --recursive

# 2. 指定 Qt 安装路径（CMakePresets 通过 QTDIR 查找 Qt）
$env:QTDIR = "C:\Qt\5.15.2\msvc2019_64"

# 3. 配置并构建（Debug）
cmake --preset Debug-x64
cmake --build out/build/debug

# 4. 运行
.\out\build\debug\src\peviewer\peviewer.exe
```

Release 构建、测试、安装、打包以及完整的环境配置和常见问题，见
[docs/build.md](docs/build.md)。

## 项目结构

| 目录 | 说明 |
| --- | --- |
| `src/peviewer` | 应用入口、主窗口、Ribbon 界面、语言管理 |
| `src/document` | 文档与文档管理器 |
| `src/editorsupport` | `Document` / `Editor` / `EditorView` 框架与注册表 |
| `src/editors` | 各 Ribbon 页签对应的编辑器视图 |
| `src/components` | 可复用界面控件（头信息、节、导入、导出、重定位、依赖树等） |
| `src/parse` | PE32 / PE32+ 只读解析（头、节、导入、导出） |
| `src/datasource` | 文件及自定义数据源抽象 |
| `src/dependencies` | 文件依赖图、DLL 定位器、API Set、模块存储 |
| `src/pestructs` | PE 结构定义 |
| `tests` | 解析、依赖、文档、编辑器框架和界面测试 |
| `3rdpty` | 第三方库（SARibbon 与 QWindowKit、Zydis 与 Zycore） |
| `docs` | 构建说明与架构设计文档 |

编辑器与页签的设计细节见
[docs/editor-architecture.md](docs/editor-architecture.md)。

## 翻译

翻译文件位于 `src/peviewer/translations/`。构建时 Qt Linguist 的 `lrelease`
会把 `.ts` 编译为 `.qm` 并嵌入程序，开发运行和安装后都不需要额外复制翻译文件。

修改界面文本后，先更新翻译条目：

```powershell
cmake --build out/build/debug --target peviewer_lupdate
```

使用 Qt Linguist 编辑 `.ts` 并完成翻译，再重新构建：

```powershell
cmake --build out/build/debug
```

`.ui` 中的文本默认可翻译；C++ 中的界面文本使用 `tr("Text")`，需要随语言切换
刷新的文本放在 `PeViewer::retranslateUi()` 中。新增语言时，在
`src/peviewer/CMakeLists.txt` 的 `TS_FILES`、`LanguageManager` 及语言分组中注册。

## clang-tidy

根目录 `.clang-tidy` 配置了静态分析、常见错误、性能及部分 C++17 检查。
clang-tidy 不接入 CMake 构建流程，通过 VS Code 或命令行单独运行。
CMake 导出的 `compile_commands.json` 提供头文件路径、宏定义和编译参数。

先配置并构建一次：

```powershell
cmake --preset Debug-x64
cmake --build out/build/debug
```

在 Visual Studio x64 开发者终端中执行，并确保 clang-tidy 在 PATH 中：

```powershell
clang-tidy src/parse/pe_module.cpp -p out/build/debug --extra-arg-before=--driver-mode=cl --extra-arg=/EHsc
```

VS Code 可启用 C/C++ 扩展的 clang-tidy，并使用 CMake Tools 提供编译参数：

```json
{
    "C_Cpp.default.configurationProvider": "ms-vscode.cmake-tools",
    "C_Cpp.codeAnalysis.clangTidy.enabled": true
}
```

执行 `C/C++: Run Code Analysis on All Files` 可检查所有项目源文件。
规则选项参考 [clang-tidy 官方文档](https://clang.llvm.org/extra/clang-tidy/)。

## 文档

- [构建与打包](docs/build.md)
- [编辑器架构设计](docs/editor-architecture.md)

## 许可证

本项目使用 [MIT License](license)。
