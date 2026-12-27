---
name: receipt-memo
description: 用户明确要求把文字、对话结论或待办清单保存为 Receipt Note 桌面小票、便签或备忘录时使用。只在要求保存时创建。
---

将指定内容保存为一张小票。用户提供原文时保留原文和换行。用户要求整理待办时，每行用 `- [ ] 任务` 或 `- [x] 已完成任务`。缺少要记录的内容时先问清楚。

调用本机 `receipt-note` 的 `create_memo(text)`。工具未加载时，使用项目内的 `tools/receipt_mcp.py`。本机在 PowerShell 中可执行以下命令，用实际内容替换示例，按原样传入 UTF-8 文本。

```powershell
$OutputEncoding = [Text.UTF8Encoding]::new($false)
@'
明天出门
- [ ] 带伞
- [x] 充好交通卡
'@ | python -X utf8 'D:\recepit-note\tools\receipt_mcp.py' --memo-stdin
```

收到 `ok: true` 后回复返回的票号。未收到确认时说明结果未确认，勿自动重发或直接改存档。
