# 构建与验证

## 2025 R2 专用版本

使用单独的源码检出目录。安装 Windows x64、带 C++ 编译工具及 Windows SDK 的 Visual Studio、Qt 5.15.2 MSVC x64 开发包、Tecplot 360 EX 2025 R2（构建 2025.2.0.81941，含 ADK），以及用于打包的 Python 3.9 以上版本。仓库不包含这些依赖。

在 VS 的 x64 Native Tools Command Prompt 中进入仓库根目录。把示例中的两个目录替换为实际安装根目录。

```bat
tools\build.cmd "Tecplot 安装目录" "Qt 5.15.2 MSVC x64 开发包目录"
python -B tools\package.py
```

构建脚本编译 `src/2025R2/language.cpp` 和 `src/2025R2/TecKeyList.cpp`，输出到 `build`。打包脚本只读取明确列出的文件，校验词库和插件入口，在 `dist` 生成 ZIP 和 SHA-256。打包前确认个人译名文件是干净的示例模板。不要将安装目录整体复制进仓库。

首发包使用已在指定版本使用的两个插件。专用主插件源码由相应的开发快照和源代码改动恢复。不同工具链、链接选项和时间戳可能产生不同的 DLL，不承诺逐字节可复现。构建号末段超过 16 位，安装器读取完整文件版本字符串。主插件内部另外检查 Windows 固定版本字段及 Qt 版本。

## 其他版本

在发行包的解压目录使用 `Install.ps1 -Mode Check` 和 `-Mode Preview`。需要编译时，安装器会选择 `src/portable.cpp`，链接目标 ADK 与匹配版本的 Qt。用 `-Qt` 指定包含 bin、include、lib 的开发包根目录。通过 `-FromSource` 可以在原版目标上显式测试该方案。详情见 [AGENT.md](AGENT.md)。

## 发布前检查

1. 在仓库根目录执行 `powershell.exe -NoProfile -File tools\check.ps1`。脚本验证 PowerShell 语法、词库、宏和版本分流。模拟不同版本只检查选择逻辑。
2. 从新 ZIP 解压，在本机用 `-Mode Check` 确认版本，使用 `-Mode Preview` 确认宏。关闭正在使用的实例后按适配指南在空白会话验证切换、退出和重新启动。
3. 检查性能、文本导出、关键帧动画、绘图面板和右键菜单。重点核对数据名称、已选项和快捷宏功能没有改变。
4. 复核新增文件和提交元数据。只上传经检查的 ZIP 和对应校验清单，保留明确的版本限制与未验证项。
