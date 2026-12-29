"""Windows integration check with a disposable EXE and the MCP Python SDK."""

import asyncio
import json
import os
import shutil
from pathlib import Path
import subprocess
import sys
import tempfile

from mcp import ClientSession, StdioServerParameters
from mcp.client.stdio import stdio_client


ROOT = Path(__file__).resolve().parents[1]
BRIDGE = ROOT / "tools" / "receipt_mcp.py"
TEXT = '第一行 "原文" & 100% | <清单>\n☐ 买豆子 ☕\n☑ 完成'


async def check_mcp(exe: Path):
    params = StdioServerParameters(command=sys.executable, args=[str(BRIDGE), "--exe", str(exe)])
    async with stdio_client(params) as streams, ClientSession(*streams) as client:
        await client.initialize()
        tool, = (await client.list_tools()).tools
        assert tool.name == "create_memo" and "备忘录" in tool.description
        assert tool.inputSchema["required"] == ["text"]
        saved = await client.call_tool("create_memo", {"text": TEXT})
        assert not saved.isError and saved.structuredContent == {"ok": True, "id": 42}
        rejected = await client.call_tool("create_memo", {"text": ""})
        assert rejected.isError and "内容为空" in rejected.content[0].text


def main():
    folder = ROOT / "build" / "memo"
    folder.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="MCP 试用 ", dir=folder) as tmp:
        work = Path(tmp)
        exe = work / "ReceiptNote.exe"
        source = work / "Mock.cs"
        source.write_text(r'''
using System;
using System.IO;
using System.Text;
class Mock {
    static int Main(string[] args) {
        if (args.Length != 1 || args[0] != "--memo-stdin") return 2;
        string dir = AppDomain.CurrentDomain.BaseDirectory;
        var input = new MemoryStream();
        Console.OpenStandardInput().CopyTo(input);
        int n = Directory.GetFiles(dir, "*.bin").Length;
        File.WriteAllBytes(Path.Combine(dir, n + ".bin"), input.ToArray());
        Console.OutputEncoding = new UTF8Encoding(false);
        if (input.Length == 0) {
            Console.WriteLine("{\"ok\":false,\"error\":\"内容为空\"}");
            return 1;
        }
        Console.WriteLine("{\"ok\":true,\"id\":42}");
        return 0;
    }
}''', encoding="utf-8-sig")
        compiler = Path(os.environ["WINDIR"]) / "Microsoft.NET/Framework64/v4.0.30319/csc.exe"
        subprocess.run([compiler, "/nologo", f"/out:{exe}", source], check=True)
        # -S leaves the SDK off the import path for command-line clients.
        command = [sys.executable, "-S", BRIDGE, "--exe", exe]
        for args in (["--memo", TEXT], ["--memo-stdin"]):
            saved = subprocess.run(command + args, input=TEXT.encode(), capture_output=True, check=True)
            assert json.loads(saved.stdout) == {"ok": True, "id": 42}
        rejected = subprocess.run(command + ["--memo-stdin"], input=b"", capture_output=True)
        assert rejected.returncode and json.loads(rejected.stdout) == {"ok": False, "error": "内容为空"}
        asyncio.run(check_mcp(exe))
        calls = [path.read_bytes() for path in sorted(work.glob("*.bin"))]
        assert calls == [TEXT.encode(), TEXT.encode(), b"", TEXT.encode(), b""]
        # Test the same script layout a fresh clone and a portable install use.
        bridge = work / "tools" / BRIDGE.name
        bridge.parent.mkdir()
        shutil.copyfile(BRIDGE, bridge)
        for folder in ("build/native", "dist"):
            location = work / folder
            location.mkdir(parents=True)
            shutil.copyfile(exe, location / exe.name)
            subprocess.run([sys.executable, "-S", bridge, "--memo", TEXT], check=True, capture_output=True)
            assert (location / "0.bin").read_bytes() == TEXT.encode()
    print("CLI and MCP checks passed.")


if __name__ == "__main__":
    main()
