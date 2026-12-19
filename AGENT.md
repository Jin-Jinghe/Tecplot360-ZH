# Tecplot 360 简体中文适配

适用于有本机文件和进程权限的 Windows Agent。目标是让用户用单独的桌面入口启动中文界面，保留原有入口。只对用户指定的 Tecplot 360 进行安装。下列命令在解压目录、64 位 Windows PowerShell 5.1 或 PowerShell 7 中执行。

## 1 识别目标

先阅读 Install.ps1。对照 SHA256SUMS.txt，用 Get-FileHash 核实每个相对路径的 SHA256。文件不一致时停止。不要要求用户全局降低脚本执行策略，不要提权覆盖安装目录。请使用可信来源的文件。

    .\Install.ps1 -Mode Check

脚本检查常见目录、卸载注册表、当前进程与 PATH。未找到时，从用户的 Tecplot 快捷方式或指定路径定位 bin\tec360.exe。多版本先按用户指定版本或唯一明确的当前实例定位，无法辨别时询问一次。下文把目标安装根目录赋给 $root。以 FileVersion 完整字符串为准，FilePrivatePart 可能截断。

    .\Install.ps1 -Mode Preview -Root $root | Format-List

检查版本、Qt、宏路径与启动参数。只读检查和预览不要求退出。安装前请用户自行保存并退出正在使用的 Tecplot，禁止强制结束进程。若已有正常工作的同版汉化入口，先验证并复用，避免重复安装。需要保留个人快捷宏时，先确认它无重复语言入口、无跨版本引用且适合该版本，再在预览、准备与安装步骤都加 -QuickMacro 指向该文件。默认包含目标安装目录的 tecplot.mcr，不修改原宏。

## 2 选择路线

- Bundled 只用于 Windows x64、2025.2.0.81941 和 Qt 5.15.2.0。原版 language.dll 与 TecKeyList.dll 配合使用，保留关键帧列表补充功能。不可将其他构建伪装成该版本。
- Source 是另一套可修改的 C++ 实现。用目标安装目录 include\TecUtil.h、lib\tpsdkbase.lib 和 Qt Widgets 编译。脚本使用本机 x64 MSVC 工具、Windows SDK 与同版本 Qt MSVC x64 开发包，尝试从 QTDIR、常规 Qt 目录及 qmake 环境定位。若未找到，核对本机实际开发包目录，通过 -Qt 指向含 include、bin、lib 的根目录。建议 VS 2022 C++ 生成工具。从开发者命令行运行时使用 x64。缺依赖时先检查本地，确需安装额外软件则说明名称、用途与空间需求，并按本机授权处理。不要安装不明 DLL 或向 Tecplot 的 bin 目录复制 Qt。
- 适配目标为 Qt Widgets 5.12 以上的 Qt 5 或 Qt 6。源码只处理匹配词条的常见菜单、右键菜单、按钮、标题、标签、工具提示和静态选项卡。它与原版覆盖范围不同，不操作数据模型、可编辑输入框和图形画布，专有控件、下拉选项、关键帧列表可能保留英文。遇到新版本差异时，核对目标 ADK 的 InitTecAddOn、TecUtilMacroAddCommandCallback、Qt 头文件、宏规范和 extendmcr 支持，优先修改解压副本的 src/portable.cpp 再编译。不要删掉兼容检查或强制加载旧 DLL。非 Windows x64、无 Qt Widgets、无适用 SDK 或接口差异无法解决时，明确报告缺失条件。

## 3 准备、验证、建立入口

    .\Install.ps1 -Mode Stage -Root $root

仅把运行文件放入当前用户 LocalAppData 下 Tecplot360-ZH 的版本专用目录。脚本输出 Destination、Exe、Arguments。在独立空白实例中用返回的 Exe 和 Arguments 启动，工作目录为 $root。检查主菜单、绘图面板、二级菜单、右键菜单、性能对话框及快捷宏面板。“中文 / English”应只有一项，双击检查中文到英文再到中文，检查退出有无报错。不要使用或保存用户科研文件。若需补译，用安装目录的“我的翻译.txt”逐行补充，切回英文再切中文。不要记录用户数据、路径或许可信息到词库。

验证通过，关闭本次空白测试实例，再运行相同参数的 Install。若没有桌面操作能力，可在用户明确要求安装时创建入口，并明确告知尚未完成界面验证。

    .\Install.ps1 -Mode Install -Root $root

通过新快捷方式再核实一次。报告目标版本、路线、插件和快捷方式路径、实际核验项及遗留英文。仅生成 DLL 或快捷方式不能视为完成界面验证。Stage 或 Install 若遇同名冲突，不覆盖现有文件。编译失败时查看输出的独立工作目录和错误信息，修复后重试。若已部署的源码版需替换，先在退出后将原专用目录改为明确的临时名称并保留个人词条，避免覆盖。

## 4 恢复

只切英文可双击语言宏或使用原启动方式。停用时退出后移除本包创建的独立桌面快捷方式即可。若用户要求卸载，先核对该入口、对应目录的 install.json 和个人译名，保留自定义内容，仅处理该版本的文件。无需修改安装目录、注册表、用户 tecplot.mcr 或其他版本。
