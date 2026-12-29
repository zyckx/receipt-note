<p align="center">
  <img src="resources/receipt.svg" width="68" alt="Receipt Note">
</p>

**Receipt Note** 是一台放在 Windows 桌面上的小票机。写下要办的事，按 `Ctrl + Enter` 出纸，向右拖动滑刀，把清单贴在桌面。办完一件就勾掉一件。

<p align="center">
  <img src="docs/images/print.png" width="260" alt="打印周六清单，拖动滑刀即可切纸">
  <img src="docs/images/snack.gif" width="306" alt="删除动画示例，奶龙把便签吃掉">
</p>

## 日常使用

| 操作 | 方法 |
| --- | --- |
| 呼出打印机 | 默认 `Ctrl + Alt + N`，在设置里可改成 M、R、J 组合键或关闭 |
| 写清单 | 使用列表按钮，或在行首输入 `- [ ]` 和 `- [x]` |
| 打印和切纸 | `Ctrl + Enter` 出纸，点击切纸键或向右拖动滑轨 |
| 叠放和抽取 | 将一张票拖到另一张上，点击票堆中的票抽出，按 `Esc` 放回 |
| 编辑和收纳 | 右击便签打开工具栏。收纳的便签可在收纳夹取回 |
| 隐藏和退出 | `Ctrl + Q` 隐藏主机，右击系统托盘图标可退出程序 |

9 款机身各有按键布局和声音。80 款纸张采用 14 种版式。打开[设置](docs/images/settings.png)可以切换简体中文、繁体中文、英语和日语，试听打印声，或用示例票预览 5 种删除动画。

| 海盐电台 | 像素掌机 | 打字机 | 奶龙 |
| :---: | :---: | :---: | :---: |
| ![电台](docs/images/radio.png) | ![掌机](docs/images/handheld.png) | ![打字机](docs/images/typewriter.png) | ![奶龙](docs/images/nailoong.png) |
| ![青竹](docs/images/bamboo.png) | ![樱桃](docs/images/cherry.png) | ![电影票](docs/images/cinema.png) | ![弯月](docs/images/moon.png) |

## Windows 构建

仓库提供源码和构建所需的机身、纸张、字体与动画素材。使用 Windows x64、Visual Studio 的“使用 C++ 的桌面开发”工作负载、MSVC、Windows SDK、CMake 和 Ninja。脚本通过 Visual Studio Installer 的 `vswhere` 定位工具。

在 PowerShell 7 中克隆仓库并进入项目目录。

```powershell
git clone https://github.com/zyckx/receipt-note.git
cd receipt-note
```

生成单文件便携版。第一步下载并编译静态 Qt 6.10.2，只需运行一次。应用首次配置时，CMake 会下载并校验 libwebp 源码。第二步编译应用并运行六组测试。

```powershell
pwsh -NoProfile -File .\tools\build-qt-static.ps1
.\tools\build.cmd
.\build\native\ReceiptNote.exe
```

已有 Qt 6 MSVC x64 开发环境时，可将 Qt 安装前缀传给 `build.cmd`，或设置 `QTDIR`。使用动态 Qt 时，程序位于 `build\desktop`，运行时需要相应的 Qt DLL 和平台插件。

```powershell
.\tools\build.cmd "C:\Qt\6.10.2\msvc2022_64"
```

单文件构建可用 `pwsh -NoProfile -File .\tools\check-portable.ps1` 复测。脚本把 EXE 复制到临时目录，检查单实例、托盘收起和恢复，不读写当前存档。

## AI 备忘录

应用提供命令行入口。下面的命令直接创建一张桌面便签，保留打印机中未完成的操作。

```powershell
.\build\native\ReceiptNote.exe --memo "周六清单`n- [ ] 买咖啡豆`n- [x] 整理照片"
```

[本机 MCP 服务](tools/receipt_mcp.py) 提供 `create_memo(text)`，也可以使用 [receipt-memo Skill](skills/receipt-memo/SKILL.md)。使用 MCP 时，在仓库根目录用 Python 3.10 或更新版本安装依赖。以下命令以 Codex CLI 为例。

```powershell
python -m pip install "mcp>=1,<2"
$bridge = (Resolve-Path .\tools\receipt_mcp.py).Path
$exe = (Resolve-Path .\build\native\ReceiptNote.exe).Path
codex mcp add receipt-note -- (Get-Command python).Source -X utf8 $bridge --exe $exe
```

`--exe` 应指向平时使用的程序。省略时，脚本依次查找 `dist/ReceiptNote.exe` 和 `build/native/ReceiptNote.exe`。调用成功后会返回票号。若没有收到确认，先查看桌面，避免重复创建。运行 `python -X utf8 tests/mcp_test.py` 可用临时程序验证命令行和 MCP 接口。

## 本地存档

项目把设置、待切小票、桌面便签和收纳夹保存到 EXE 旁的 `data/receipts.json`。不同目录的程序各自使用独立存档。迁移时先处理未打印的草稿，从托盘退出，再把程序与 `data` 目录一起复制。尚未打印的输入和未重印的编辑内容仅保留在内存中。

## 开发与许可

- [构建与测试记录](docs/Qt重构实测.md) 包含源码索引、界面测试和滚动性能测量。
- [早期分析记录](docs/原版分析.md) 保留了参考版本的交互与尺寸记录，运行和编译当前程序无需原安装包。
- 项目代码采用 [MIT 许可](LICENSE)。第三方组件、字体及角色素材的许可范围见 [第三方与素材说明](THIRD_PARTY.md)。
