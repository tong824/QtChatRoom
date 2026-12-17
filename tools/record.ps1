# Demo recording orchestration (pure PowerShell + gdigrab via ffmpeg).
# Workflow: keep the server and three clients running, then this script stages
# one window at a time by minimizing the others, records the close-up sequence,
# simulates an abnormal disconnect, and finally shows the git history.
# Note: window handles are resolved from running processes at start time; the
# abnormal-kill target PID is configured below.

$ErrorActionPreference = 'Continue'
$proj = "C:\Users\86134\Desktop\ChatRoomExperiment4"
$raw  = Join-Path $proj "docs\demo_raw4.mp4"

$ff = python -c "import imageio_ffmpeg;print(imageio_ffmpeg.get_ffmpeg_exe())"

Add-Type @"
using System;using System.Runtime.InteropServices;
public class RW{
 [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h,int n);
 [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h,int x,int y,int cx,int cy,bool r);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h,IntPtr a,int x,int y,int cx,int cy,int f);
}
"@

# --- resolve running processes / window handles -----------------------------
$serverProc = Get-Process ChatServer -ErrorAction SilentlyContinue | Select-Object -First 1
$clientProcs = @(Get-Process ChatClient -ErrorAction SilentlyContinue)
$SERVER = $serverProc.MainWindowHandle
# Alice / Bob / Carol are the three ChatClient windows in launch order.
$ALICE  = if ($clientProcs.Count -ge 1) { $clientProcs[0].MainWindowHandle } else { [IntPtr]::Zero }
$BOB    = if ($clientProcs.Count -ge 2) { $clientProcs[1].MainWindowHandle } else { [IntPtr]::Zero }
$CAROL  = if ($clientProcs.Count -ge 3) { $clientProcs[2].MainWindowHandle } else { [IntPtr]::Zero }

# PID of the Bob client used for the abnormal-disconnect demo.
$BOB_PID = if ($clientProcs.Count -ge 2) { $clientProcs[1].Id } else { 0 }

function Min($h) { if ($h -ne [IntPtr]::Zero) { [RW]::ShowWindow($h,6) | Out-Null } }
function Stage($Target,$x,$y,$cx,$cy){
  $all=@($SERVER,$ALICE,$BOB,$CAROL)
  foreach($w in $all){ if($w -ne $Target){ Min $w } }
  if($Target -eq [IntPtr]::Zero){ return }
  [RW]::ShowWindow($Target,9)|Out-Null
  [RW]::MoveWindow($Target,$x,$y,$cx,$cy,$true)|Out-Null
  $TOP=[IntPtr]0;$F=0x10 -bor 0x40
  [RW]::SetWindowPos($Target,$TOP,$x,$y,$cx,$cy,$F)|Out-Null
}

Remove-Item $raw -Force -ErrorAction SilentlyContinue

$a=@('-y','-f','gdigrab','-framerate','25','-i','desktop','-t','48',
     '-c:v','libx264','-preset','veryfast','-crf','23',
     '-pix_fmt','yuv420p','-movflags','+faststart',$raw)
$rec=Start-Process -FilePath $ff -ArgumentList $a -PassThru -WindowStyle Hidden
Write-Output ("recorder pid="+$rec.Id)

# 1 server 0-8s
Stage $SERVER 0 0 760 560
Start-Sleep -Seconds 8

# 2 Alice 8-16s
Stage $ALICE 0 0 640 520
Start-Sleep -Seconds 8

# 3 Bob 16-24s
Stage $BOB 0 0 640 520
Start-Sleep -Seconds 8

# 4 Carol 24-30s
Stage $CAROL 0 0 640 520
Start-Sleep -Seconds 6

# 5 abnormal disconnect: back to server, kill Bob 30-42s
Stage $SERVER 0 0 760 560
Start-Sleep -Seconds 2
if ($BOB_PID -gt 0) { Stop-Process -Id $BOB_PID -Force -ErrorAction SilentlyContinue }
Start-Sleep -Seconds 10

# 6 git history 42-48s
foreach($w in @($SERVER,$ALICE,$BOB,$CAROL)){ Min $w }
$cmd=Start-Process cmd -ArgumentList '/k',"cd /d `"$proj`" && git log --oneline --graph --decorate" -PassThru
Start-Sleep -Seconds 2
$cmd.Refresh();$ch=$cmd.MainWindowHandle
[RW]::ShowWindow($ch,9)|Out-Null
[RW]::MoveWindow($ch,0,0,760,560,$true)|Out-Null
$TOP=[IntPtr]0;$F=0x10 -bor 0x40
[RW]::SetWindowPos($ch,$TOP,0,0,760,560,$F)|Out-Null
Start-Sleep -Seconds 8
Write-Output "done"
