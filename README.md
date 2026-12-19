# Tecplot 360 简体中文插件

## 复制给 Agent，一句话安装

先保存工作并退出 Tecplot。把下面整段发给能联网、操作本机的 Agent，无需手动下载安装包。

```text
请从 https://github.com/Jin-Jinghe/Tecplot360-ZH 下载最新 Release 中的
Tecplot360-ZH-Agent.zip，核对 SHA-256 后解压，按包内 AGENT.md 检测并适配
本机 Tecplot 360 版本，安装中文插件，验证中英文切换，保留原有英文启动方式。
```

从桌面的 **中文版** 快捷方式启动，在 **快捷宏面板** 双击 **中文 / English** 即可切换。电脑上有多个版本时，在提示词末尾加上目标版本即可。

**[手动下载安装包](https://github.com/Jin-Jinghe/Tecplot360-ZH/releases/latest/download/Tecplot360-ZH-Agent.zip)**　·　[查看校验值](https://github.com/Jin-Jinghe/Tecplot360-ZH/releases/latest)　·　[手动安装步骤](#手动安装或预览)　·　[报告漏译](https://github.com/Jin-Jinghe/Tecplot360-ZH/issues/new)

支持 Windows x64。预编译插件适用于 **2025 R2** 指定构建，其他版本的源码适配仍在试验中。[查看兼容性](#哪些版本可以用)

## 汉化前后对比

以下为 Tecplot 360 EX 2025 R2 实机截图。左侧是英文，右侧是简体中文，点击图片可查看原图。

<table>
<thead><tr><th width="50%">汉化前 · English</th><th width="50%">汉化后 · 简体中文</th></tr></thead>
<tbody>
<tr><td align="center"><img width="344" src="docs/images/view-en.png" alt="View 英文菜单及快捷键"></td><td align="center"><img width="349" src="docs/images/view-zh.png" alt="视图中文菜单，保留原快捷键"></td></tr>
<tr><td colspan="2" align="center"><strong>视图菜单</strong>　命令名称变为中文，Ctrl+F 等快捷键保持不变。</td></tr>
<tr><td align="center"><img width="342" src="docs/images/performance-en.png" alt="Performance 英文设置窗口"></td><td align="center"><img width="311" src="docs/images/performance-zh.png" alt="性能中文设置窗口，显示渲染、按需加载、变量求导和状态信息"></td></tr>
<tr><td colspan="2" align="center"><strong>性能设置</strong>　对照查看按需加载、内存阈值和变量求导选项。</td></tr>
</tbody>
</table>

<details>
<summary><strong>再看两组对比 · 变量格式和快捷宏面板</strong></summary>

<table>
<thead><tr><th width="50%">汉化前 · English</th><th width="50%">汉化后 · 简体中文</th></tr></thead>
<tbody>
<tr><td align="center"><img src="docs/images/format-en.png" alt="英文变量格式列表，包含 Density"></td><td align="center"><img src="docs/images/format-zh.png" alt="中文变量格式列表，保留原始变量名 Density"></td></tr>
<tr><td colspan="2" align="center"><strong>变量格式</strong>　Best 译为「自动」，数据里的 X、Y、Z 和 Density 保留原名。</td></tr>
<tr><td align="center"><img src="docs/images/quick-en.png" alt="Quick Macro Panel 中选中的中文 / English 入口"></td><td align="center"><img src="docs/images/quick-zh.png" alt="快捷宏面板中选中的中文 / English 入口"></td></tr>
<tr><td colspan="2" align="center"><strong>快捷宏面板</strong>　双击选中的「中文 / English」即可切换。其余宏因个人配置而异。</td></tr>
</tbody>
</table>
</details>

## 哪些版本可以用

| 环境 | 安装方案 | 已知限制 |
| --- | --- | --- |
| Tecplot 360 EX 2025 R2，构建 `2025.2.0.81941`，Qt `5.15.2.0` | 使用两个随包插件，无需编译 | 以完整构建号为准 |
| 其他采用 Qt Widgets 的 Windows x64 版本 | 尝试使用目标 ADK 和匹配的 Qt MSVC SDK 编译 | 实验性。未在其他真实版本验证，专用控件可能保留英文 |
| macOS、Linux、32 位或非 Qt Widgets 界面 | 暂不支持 | 请勿加载此包内的 DLL |

词库包含 3,438 条英中对照，覆盖菜单、绘图控制面板、常见对话框和右键菜单等。用户数据、变量名和文件名不作为翻译目标。新增界面、部分系统窗口及第三方插件可能仍显示英文。

## 手动安装或预览

从 Release 页面下载 `Tecplot360-ZH-Agent.zip` 并核对 SHA-256。GitHub 自动生成的 Source code 归档不含预编译插件。完整解压，在含有 `Install.ps1` 的目录打开 64 位 PowerShell 5.1 或 7。

```powershell
.\Install.ps1 -Mode Check
.\Install.ps1 -Mode Preview | Format-List
.\Install.ps1 -Mode Install
```

前两行只做检测和预览。确认目标后再执行第三行。若有多个版本，每条命令都可加 `-Root "目标安装目录"`，该目录应包含 `bin\tec360.exe`。缺少开发包时请先阅读 [适配指南](AGENT.md)。不要修改全局脚本策略或替换 Tecplot 的 Qt 文件。

安装目录为当前用户的 `%LOCALAPPDATA%\Tecplot360-ZH\` 下的版本子目录。安装程序用独立宏加载目标安装目录的快捷宏，保留原来的个人宏文件。使用自定义入口时可以通过 `-QuickMacro` 指定已核实的宏文件。

## 修改一个译名

1. 用记事本打开安装目录中的 `我的翻译.txt`。
2. 将对应行改成 `Slices=切面`，没有这一行就新增一行。保存为 UTF-8。
3. 在快捷宏面板切回英文，再切换到中文。要恢复默认译名，在行首加 `#` 后再次切换。

## 恢复英文与卸载

使用原快捷方式即可恢复原有环境。停用时退出 Tecplot，移除本项目创建的中文版桌面入口。彻底卸载前先保留个人译名，对照 `install.json` 确认对应的版本目录。无需改动原程序、注册表或个人快捷宏。

## 源码和贡献

- [2025 R2 插件源码](src/2025R2) 包括主界面翻译、关键帧列表及部分原生对话框的补充翻译。
- [跨版本适配源码](src/portable.cpp) 使用目标版本的 Tecplot ADK 和 Qt Widgets，覆盖范围与专用版有差异。
- [翻译词库](files/zh.tsv) 每行由英文原文、一个制表符和简体中文组成。
- [构建与检查](BUILD.md) 说明如何从源码构建、打包和核验。
- [安全与隐私](SECURITY.md) 说明本地操作范围和问题反馈注意事项。

提交漏译时请附上构建号、菜单路径、英文原文和建议译名。截图只截相关控件，遮住文件名、研究数据、账户和授权信息。

本项目为非官方社区项目，需自行安装 Tecplot 360。安装包不含 Tecplot 主程序、许可证或 Qt 运行库。原创代码按 [MIT](LICENSE) 许可发布。Tecplot 和 Qt 属于各自权利人，本项目与其官方团队无隶属关系。

**English** · Unofficial Simplified Chinese localization for Tecplot 360 on Windows x64. The prebuilt plug-ins target build 2025.2.0.81941 only. Other Qt Widgets builds use an experimental source port. The original Tecplot installation is left intact.
