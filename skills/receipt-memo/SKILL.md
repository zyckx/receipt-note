---
name: receipt-memo
description: 用户明确要求把文字、对话结论或待办清单保存为 Receipt Note 桌面小票、便签或备忘录时使用。只在要求保存时创建。
---

将指定内容保存为一张小票。用户提供原文时保留原文和换行。用户要求整理待办时，每行用 `- [ ] 任务` 或 `- [x] 已完成任务`。缺少要记录的内容时先问清楚。

调用本机 `receipt-note` 的 `create_memo(text)`。工具未加载时，在 Receipt Note 仓库根目录使用 `tools/receipt_mcp.py`。脚本优先使用 `dist/ReceiptNote.exe`，没有便携版时使用 `build/native/ReceiptNote.exe`。若用户指定其他程序位置，传入 `--exe` 指向该文件，确保便签写入正确的存档。PowerShell 示例中的内容应替换为实际备忘录，按原样传入 UTF-8 文本。

```powershell
$OutputEncoding = [Text.UTF8Encoding]::new($false)
@'
明天出门
- [ ] 带伞
- [x] 充好交通卡
'@ | python -X utf8 .\tools\receipt_mcp.py --memo-stdin
```

收到 `ok: true` 后回复返回的票号。未收到确认时说明结果未确认，勿自动重发或直接改存档。
