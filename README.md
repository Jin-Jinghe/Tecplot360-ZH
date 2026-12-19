# Tecplot 360 简体中文插件

为 Windows x64 版 Tecplot 360 提供独立的中文启动入口。可以在快捷宏面板双击 **中文 / English** 来回切换，也可以保留原来的英文启动方式。

**[下载中文安装包](https://github.com/Jin-Jinghe/Tecplot360-ZH/releases/latest/download/Tecplot360-ZH-Agent.zip)**　·　[查看版本说明和校验值](https://github.com/Jin-Jinghe/Tecplot360-ZH/releases/latest)　·　[报告漏译](https://github.com/Jin-Jinghe/Tecplot360-ZH/issues/new)

> Windows x64 · 3,438 条英中对照 · 非官方社区项目
> 需要自行安装并合法使用 Tecplot 360。发布包不含 Tecplot 程序、许可证、Qt 运行库或开发工具。

## 用一句话安装

下载上面的 **Tecplot360-ZH-Agent.zip**，交给可以操作本地电脑的 Agent，发送下面这句话即可。GitHub 自动生成的 Source code 压缩包只含源码，安装时请选带 Agent 的附件。

> 请按压缩包内的 AGENT.md 自动适配并安装本机 Tecplot 360 中文版，验证中英文切换。

先保存工作并退出 Tecplot。如果装有多个版本，可以在提示词末尾指定版本或目录。安装后从桌面带「中文版」的快捷方式启动。

## 哪些版本可以用

| 环境 | 安装方案 | 已知限制 |
| --- | --- | --- |
| Tecplot 360 EX 2025 R2，构建 `2025.2.0.81941`，Qt `5.15.2.0` | 使用两个随包插件，无需编译 | 以完整构建号为准 |
| 其他采用 Qt Widgets 的 Windows x64 版本 | 尝试使用目标 ADK 和匹配的 Qt MSVC SDK 编译 | 实验性。未在其他真实版本验证，专用控件可能保留英文 |
| macOS、Linux、32 位或非 Qt Widgets 界面 | 暂不支持 | 请勿加载此包内的 DLL |

词库覆盖菜单、绘图控制面板、常见对话框和右键菜单等。用户数据、变量名和文件名不作为翻译目标。新增界面、部分系统窗口及第三方插件可能仍显示英文。

## 手动安装或预览

从可信来源下载并核对 Release 页面列出的 SHA-256。完整解压，在含有 `Install.ps1` 的目录打开 64 位 PowerShell 5.1 或 7。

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

本项目原创代码按 [MIT](LICENSE) 许可发布。Tecplot 和 Qt 属于各自权利人，本项目与其官方团队无隶属关系。

**English** · Unofficial Simplified Chinese localization for Tecplot 360 on Windows x64. The prebuilt plug-ins target build 2025.2.0.81941 only. Other Qt Widgets builds use an experimental source port. The original Tecplot installation is left intact.
