param([string]$Executable = "$PSScriptRoot\..\build\native\ReceiptNote.exe")
$ErrorActionPreference = 'Stop'
$exe = (Resolve-Path -LiteralPath $Executable).Path
$work = Join-Path (Split-Path $PSScriptRoot) ('build\isolated-' + [Guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $work | Out-Null
$file = Join-Path $work 'ReceiptNote.exe'
Copy-Item -LiteralPath $exe -Destination $file
if ((Get-ChildItem -LiteralPath $work).Count -ne 1) { throw 'Expected one file before launch' }
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class ReceiptSmoke {
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr hwnd, int message, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] public static extern bool PostThreadMessage(uint id,int msg,IntPtr w,IntPtr l);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hwnd,IntPtr processId);
    [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr hwnd);
}
'@
$before = $env:Path
$children = @()
try {
    $env:Path = "$env:WINDIR\System32;$env:WINDIR"
    $env:QT_QPA_PLATFORM_PLUGIN_PATH = $null
    $env:QT_PLUGIN_PATH = $null
    $env:QT_QPA_PLATFORM = $null
    function Start-ReceiptCheck {
        Start-Process -FilePath $file -WorkingDirectory $work -WindowStyle Hidden -PassThru
    }
    $children += Start-ReceiptCheck
    $children += Start-ReceiptCheck
    Start-Sleep -Seconds 3
    $running = @($children | Where-Object { -not $_.HasExited })
    if ($running.Count -ne 1) { throw "Expected one instance, found $($running.Count)" }
    $app = $running[0]
    $app.Refresh()
    $handle = $app.MainWindowHandle
    if (!$handle -or $app.MainWindowTitle -ne 'Receipt Note') { throw 'Printer not visible' }
    $thread = [ReceiptSmoke]::GetWindowThreadProcessId($handle,0)
    [void][ReceiptSmoke]::PostMessage($handle,0x10,0,0)
    Start-Sleep -Milliseconds 700
    if ([ReceiptSmoke]::IsWindowVisible($handle) -or $app.HasExited) { throw 'Close to tray failed' }
    $saved = Get-Content -LiteralPath (Join-Path $work 'data\receipts.json') -Raw | ConvertFrom-Json
    if ($saved.settings.skin -ne 0 -or $saved.notes.Count) { throw 'Unexpected initial skin or receipt count' }
    $again = Start-ReceiptCheck
    $children += $again
    if (!$again.WaitForExit(5000)) { throw 'Repeated launch did not exit' }
    Start-Sleep -Milliseconds 600
    if (![ReceiptSmoke]::IsWindowVisible($handle)) { throw 'Existing printer was not reopened' }
    $app.Refresh()
    $blocked = @($app.Modules | Where-Object ModuleName -Match '^(Qt6|qwindows|MSVCP14|VCRUNTIME14)')
    if ($blocked.Count) { throw "Unexpected runtime modules: $($blocked.ModuleName)" }
    $cpu = $app.TotalProcessorTime.TotalMilliseconds
    Start-Sleep -Seconds 30
    $app.Refresh()
    $result = [ordered]@{
        sha256 = (Get-FileHash -LiteralPath $file).Hash
        bytes = (Get-Item -LiteralPath $file).Length
        pid = $app.Id
        simultaneousLaunchCount = $running.Count
        closeToTrayAndReopen = $true
        initialSkin = $saved.settings.skin
        idleSeconds = 30
        privateMiB = [Math]::Round($app.PrivateMemorySize64 / 1MB,2)
        workingSetMiB = [Math]::Round($app.WorkingSet64 / 1MB,2)
        cpuTimeMs = [Math]::Round($app.TotalProcessorTime.TotalMilliseconds - $cpu,2)
        runtimeDlls = $blocked.Count
    }
    [void][ReceiptSmoke]::PostThreadMessage($thread,0x12,0,0)
    if (!$app.WaitForExit(5000)) { throw 'Process did not exit on WM_QUIT' }
    if ($app.ExitCode -ne 0) {throw "Unexpected exit $($app.ExitCode)"}
    if (Test-Path -LiteralPath (Join-Path $work 'data\receipts.json.lock')) { throw 'Lock remained after exit' }
    $result | ConvertTo-Json
} finally {
    $env:Path = $before
    foreach ($p in $children) {
        if (!$p.HasExited -and $p.Path -eq $file) { $p.Kill() }
    }
}
