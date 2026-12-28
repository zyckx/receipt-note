双击 [Fluent 滚动版 ReceiptNote.exe](dist/Fluent滚动版/ReceiptNote.exe) 即可运行 Windows x64 便携版。原版和精简版仍保留在原目录。各版本使用所在目录的 `data` 存档。首次打开使用简体中文和德系工业外壳。点机身上的齿轮，在设置顶部点缩略图即可切换九款皮肤。选择即时保存，重启后继续使用。

设置、收纳夹、输入框和长票上的滚动条会在靠近时展开，停止操作后自动淡出。可以拖动滑块、点击轨道翻页，或在桌面票上用 Page Up、Page Down、Home 和 End。下拉框收起时滚轮只滚动页面，展开纸张选择器后滚轮切换分类。

在设置右下角选「奶龙」。左侧输入文字，点打印看它捧腹大笑，点右侧的肚子听它抱头笑，切纸时它会笑倒在底座上。出纸后就能切，不用等笑声结束。选择「打印与切纸 → 捧腹大笑」也可以把这套声音用在其他机身上。[看有声演示](output/Qt实机/奶龙小票机.mp4) · [听笑声](output/Qt实机/捧腹大笑.wav)

[四款机械机身](output/Qt实机/新增打印机.png) 各有不同的键位。海盐电台把四颗工具键集中在右侧，像素掌机分列在屏幕两侧，户外机能沿左侧竖排。打字机的圆键在纸架下方，长条键负责打印和切纸。

在[设置 → 打印与切纸](output/Qt实机/音效设置.png)里选「跟随皮肤」，换机身时音效也会跟着换。也可以固定使用任意一套。开启「声音」后，选中音效会自动试听，点「试听」可重播。试听不会出纸或占用票号。[试听前八款机身](output/Qt实机/八款打印与切纸音效.wav)

点「设置 → 纸张」浏览 [80 款纸张主题](output/Qt实机/纸张主题.png)。用左侧分类或滚轮翻组，鼠标移到票样上可看放大预览，点选应用，按 Esc 取消。右击桌面小票可单独换纸，整叠换纸可用批量设置。

同一份清单可以排成[电影票、甜品集章卡、风景明信片或花笺](output/Qt实机/纸张版式.png)。勾选任务时，甜味系列会盖章，渐变系列的进度环会随之更新。想保留热敏纸票头和大条码，选「经典」。

在「设置 → 删除动画」选[奶龙吃票](output/Qt实机/奶龙吃票.mp4)，奶龙会把便签卷进嘴里，咬两口，吞下后捧腹大笑。也可选[揉纸入桶、纸飞机、星尘消散或碎纸机](output/Qt实机/删除动画.mp4)。每次选中后，设置窗口旁都会用一张临时示例小票自动预览。再选一次可重播，预览不占票号，也不会删除实际小票。桌面单张和整叠删除都使用所选效果，默认沿用碎纸机。

[下拉框重绘对照](output/Qt实机/下拉框对照.html) · [原版与 Qt 动效对照](output/Qt实机/动效对照.html) · [带音效的 MP4](output/Qt实机/动效对照.mp4) · [屏幕和票面对照](output/Qt实机/票面对照.html) · [外壳材质前后对照](output/Qt实机/材质对照.html) · [四款实机对照](output/Qt实机/四款对照.html) · [设置截图](output/Qt实机/settings.png) · [重构说明与测试](docs/Qt重构实测.md) · [外壳设计稿](output/外壳方案/四款对照.html)

换皮肤时，屏幕字体、票头、纸纹、行距、条码和切口一起切换。想复现效果图中的票面，选择 S 号白纸、标准字号、热敏打印体，打开条码并关闭日期。新存档默认使用这组设置，已有存档沿用原来的选择。

输入内容，按 Ctrl+Enter 出纸。待纸张展开后，点击切纸键、滑块或滑轨即可切纸。也可以从滑轨任意位置按住鼠标左键，向右拖到末端，把小票贴到桌面。电源键会隐藏主机，右键托盘图标可退出。设置与已打印内容保存在程序旁的 `data/receipts.json`。未打印的输入只在当前进程内保留。

按 **Ctrl+Alt+N** 从其他程序、托盘或屏幕侧边呼出打印机。可在「设置 → 呼出快捷键」改用 Ctrl+Alt+M、R、J 或关闭。按 Ctrl+Q 隐藏主机。

把一张小票拖到另一张的纸面，松手叠放。点票堆中的一张可抽出，按 Esc 放回。主机的叠放键可收拢全部散票或展开当前票堆。桌面共用一叠，新票会加入已有的票堆。

## AI 备忘录

在已接入的 AI 客户端里说「帮我把明天取快递、买咖啡豆做成一张可勾选的桌面小票」。工具 `create_memo(text)` 直接保存小票并返回票号。每行以 `- [ ]` 或 `- [x]` 开头可生成待办或已完成项。主机中的草稿和待切小票会保留。

可使用 [receipt-memo Skill](skills/receipt-memo/SKILL.md) 或 [本机 MCP 服务](tools/receipt_mcp.py)。以下为新环境的 PowerShell 接入命令，需 Python 3.10+。在项目根目录执行，客户端重新加载工具后即可使用。

```powershell
python -m pip install "mcp>=1,<2"
codex mcp add receipt-note -- (Get-Command python).Source -X utf8 (Resolve-Path tools/receipt_mcp.py).Path
```

仅通过命令行保存可用 `python -X utf8 tools/receipt_mcp.py --memo "明天带伞"`，无需安装 MCP 包。脚本默认启动项目下的 `dist/ReceiptNote.exe`。要写入滚动版存档，可在脚本参数中指定 `--exe "dist/Fluent滚动版/ReceiptNote.exe"`。程序通过当前用户的本机管道收取内容，写入成功后才返回票号。部分客户端会在会话结束时关闭由它启动的进程。先双击打开打印机，结束会话后桌面小票仍会显示。

## 原版 0.2.35 分析

打开 [原版界面对照](原版界面对照.html) 可离线查看 22 个画面。左侧切换状态，右侧点击部件可在图上标出位置，再点取消。默认显示等待切纸的画面。

| 查阅内容 | 文件 |
|---|---|
| 外壳、纸面、字形、颜色、阴影和控件实测值 | [界面与字体](docs/界面与字体.md) · [机器可读测量值](output/playwright/measurements.json) |
| 草稿、出票、切纸、重编、叠放、归档与旧数据 | [功能与数据](docs/功能与数据.md) |
| 多窗、点击穿透、抽出选址、吸附与托盘 | [窗口与交互](docs/窗口与交互.md) |
| 关键帧、曲线、手势阈值和 16 种声音 | [动效与声音](docs/动效与声音.md) |
| 本机编译条件、模块划分与分阶段验收 | [Qt 迁移计划](docs/Qt迁移计划.md) |

## 原版行为与尺寸

1. **切纸时才生成新票号。** 输入后按 Ctrl+Enter，机内小票先显示 `No.---`，出纸开始 930 ms 后解锁。旋钮可点击或向右滑动。重印已有票保留原编号、创建时间和位置。
2. **窗口大小与绘制大小分开处理。** S 档空闲窗口 340 × 272，机壳 298 × 248，纸宽 202。示例出票后纸面从窗口内 (58, 259) 落到 (58, 303)，散票窗口接在 (48, 273)，纸面在散票窗口内从 (10, 30) 开始。两者相加正好吻合。这是判断切纸是否跳位的直接依据。
3. **单进程仍需要多个顶层窗口。** 原版在 Windows 有八种窗口角色。强行塞进一张全屏透明画布会改变跨应用点击、置顶、焦点和多屏移动行为。优先实测两个重叠散票与后方应用的点击路径。
4. **字体可用，格式要转换。** 本机 Qt 6.12.1 的 Windows 插件直接注册原 WOFF2 为 0/8，解压 OTF 后为 8/8。四款 OTF 共 34.05 MiB。建议按使用场景加载，分别测冷启动、首次中文出票和首次切换打字机体的开销。

## 取证范围

输入为 `Receipt-Note-0.2.35-x64.exe`，大小 149,457,057 字节。工作副本与下载目录原件的 SHA-256 均为 `8921F6B350FBE51E296310AFCCCDB9E4FD0E00AA279BF77D851BF0E0D94804EB`。7-Zip 识别为 NSIS 3 Unicode，Windows 签名状态为 NotSigned。安装器保存在本机 `original/` 目录，分析压缩包省去安装器、编译产物和 Qt DLL。

包内路径为 `$PLUGINSDIR/app-64.7z → resources/app.asar`。内层归档包含 75 个文件，解压共 393,596,763 字节。主程序中可读到 `Electron/45.6.1` 和 `Chrome/156.0.8078.129`。原始 [app.asar](reference/app.asar) 为 18,375,840 字节，SHA-256 为 `2C1D56CC58C0D119541C772E9F69431EC1F61288571B9A7F470CC540E47BD469`。

[原包文件清单](reference/manifest.json) 包含 24 个文件，逐项匹配 ASAR 索引的长度与 SHA-256。包括 1 份包描述、9 个程序与样式文件、4 个字体、5 份字体许可和 5 个图标。这里取得的是发行包内容，未见作者的版本库、测试、打包配置或未发布源文件。

| 入口 | 原版职责 |
|---|---|
| [main.cjs](reference/app/src/main.cjs) | Electron 主进程管理窗口、托盘、单实例、状态更新和落盘 |
| [preload.cjs](reference/app/src/preload.cjs) | 向渲染进程暴露受限的窗口、状态、手势和声音接口 |
| [model.js](reference/app/src/model.js) | 状态转换、行解析、序号、外观、旧版数据归一化 |
| [renderer.js](reference/app/src/renderer.js) · [style.css](reference/app/src/style.css) | 同一套 DOM 按窗口角色渲染。壳体、切刀、纸齿、装饰和条码在代码中生成 |
| [loose-note-hit.cjs](reference/app/src/loose-note-hit.cjs) · [stack-placement.cjs](reference/app/src/stack-placement.cjs) | 纸面命中优先级、悬浮工具条、抽出避让 |
| [sounds.js](reference/app/src/sounds.js) | Web Audio 生成短音、噪声、带通滤波与包络 |

## 原版分析阶段的检查

- [12 项参考测试](tools/verify.cjs) 均通过。使用 Node 内置测试模块、原版纯逻辑和合成数据。命令为 `node --test tools/verify.cjs`。
- [截图脚本](tools/capture.cjs) 在本机 Chromium 156.0.8078.4 离线加载原版 HTML、CSS、JS 和字体。以内存接口代替 Electron IPC，进入原生窗口对应的渲染分支，未使用网页演示分支。通过输入、Ctrl+Enter、出纸锁定、短拖回弹、点击切纸、勾选检查。其余窗口用预置状态渲染，四个动效画面用原 CSS 在指定时间定格。
- [对照页生成器](tools/gallery.cjs) 检查每张 PNG 的宽高并嵌入 HTML。逐项切换 22 个画面，核对标记框、放大倍数、深色底与窄屏布局。
- [本机字体探针](build/font-probe/run.cmd) 使用 MSVC 和 Qt 6 Windows 插件，对原字体、OTF 和系统 TTF 对照进行加载。详见 [原始结果](build/font-probe/results.txt) 和 [解压后结果](build/font-probe/results-otf.txt)。

本机重抓画面可在工作目录运行以下 PowerShell 命令。脚本只依赖本机已缓存的 Playwright 和浏览器，生成的对照页可单独打开。

```powershell
$env:NODE_PATH = "$env:LOCALAPPDATA\npm-cache\_npx\e41f203b7505f1fb\node_modules"
$env:CHROMIUM_EXE = "$env:LOCALAPPDATA\ms-playwright\chromium_headless_shell-1248\chrome-headless-shell-win64\chrome-headless-shell.exe"
node tools/capture.cjs
if ($LASTEXITCODE -eq 0) { node tools/gallery.cjs }
```

原版分析阶段未运行原版安装器或桌面进程，未读取用户存档。原版截图只反映渲染层。Qt 版的运行结果见[本机测试记录](docs/Qt重构实测.md)。
