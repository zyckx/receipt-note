## 代码和素材范围

[MIT 许可](LICENSE)适用于本仓库的项目代码。字体、第三方组件和单独授权的角色素材按下列说明使用。

| 内容 | 来源与许可 |
| --- | --- |
| Qt 6 | 构建使用 Qt Core、Gui、Widgets、Network，测试使用 Qt Test。参阅 [Qt 许可说明](https://doc.qt.io/qt-6/licensing.html)及[静态构建脚本](tools/build-qt-static.ps1)。构建所用 Qt 源码包内含各模块及其第三方依赖的许可文本。 |
| libwebp | [libwebp 1.6.0](https://github.com/webmproject/libwebp/tree/v1.6.0) 的[许可文本](https://github.com/webmproject/libwebp/blob/v1.6.0/COPYING)随程序嵌入 `:/licenses/libwebp.txt`。构建工具编码动画，应用只链接解码部分。 |
| Fusion Pixel | 三种地区字形随项目提供。[主许可](resources/fonts/fusion-pixel/OFL.txt)和[字体来源许可](resources/fonts/fusion-pixel/LICENSES)随字体保留。 |
| Receipt Typewriter CJK | 基于 Noto Serif CJK SC Regular 2.003 的字体子集，以 OTF 格式打包。见[随附许可及来源](resources/fonts/noto-serif-cjk/OFL.txt)。 |
| 奶龙形象、动作和笑声 | 维护者已确认获准将相关画面及声音随项目公开再分发。对应文件位于 [resources/naiwa](resources/naiwa)，演示见 [奶龙机身](docs/images/nailoong.png)和[奶龙吃票](docs/images/snack.gif)。角色和音视频素材不包含在代码的 MIT 授权中。 |

仓库保留的是 Qt 应用实现、构建输入和测试。研究阶段使用的 Electron 安装包、解包源码和个人小票数据均未随项目发布。
