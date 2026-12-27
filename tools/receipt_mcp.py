"""Create Receipt Note memos from the command line or an MCP stdio client."""

import argparse
import json
from pathlib import Path
import subprocess
import sys


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, default=Path(__file__).resolve().parents[1] / "dist" / "ReceiptNote.exe")
    source = parser.add_mutually_exclusive_group()
    source.add_argument("--memo", metavar="TEXT")
    source.add_argument("--memo-stdin", action="store_true")
    args = parser.parse_args()

    def create_memo(text: str) -> dict[str, int | bool]:
        """将文字保存为一张桌面小票备忘录，支持多行文字和清单，返回新小票的票号。"""
        result = subprocess.run(
            [args.exe, "--memo-stdin"],
            input=text.encode("utf-8"),
            capture_output=True,
            creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0),
        )
        try:
            reply = json.loads(result.stdout)
        except ValueError as exc:
            detail = (result.stderr or result.stdout).decode("utf-8", errors="replace").strip()
            raise RuntimeError(f"Receipt Note ({result.returncode}): {detail or exc}") from exc
        if result.returncode or not reply["ok"]:
            raise RuntimeError(reply["error"])
        return reply

    if args.memo is not None or args.memo_stdin:
        try:
            text = sys.stdin.buffer.read().decode("utf-8") if args.memo_stdin else args.memo
            reply = create_memo(text)
        except (OSError, RuntimeError, UnicodeError) as exc:
            reply = {"ok": False, "error": str(exc)}
        sys.stdout.buffer.write((json.dumps(reply, ensure_ascii=False) + "\n").encode("utf-8"))
        return 0 if reply["ok"] else 1

    from mcp.server.fastmcp import FastMCP

    server = FastMCP("Receipt Note", log_level="WARNING")
    server.add_tool(create_memo)
    server.run(transport="stdio")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
