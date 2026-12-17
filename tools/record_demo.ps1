# Real desktop screen recording fallback (gdigrab). ASCII only.
$ErrorActionPreference = 'Continue'

$ff = python -c "import imageio_ffmpeg;print(imageio_ffmpeg.get_ffmpeg_exe())"
$raw = "C:\Users\86134\Desktop\ChatRoomExperiment4\docs\demo_raw.mp4"

Add-Type @"
using System;using System.Runtime.InteropServices;
public class RW{
 [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h,int n);
 [DllImport("user32.dll")] public static extern bool MoveWindow(IntPtr h,int x,int y,int cx,int cy,bool r);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h,IntPtr a,int x,int y,int cx,int cy,int f);
}
"@

$SERVER=1185094; $ALICE=2297722; $BOB=10817152; $CAROL=2296082
$BOB_PID=7368

Remove-Item $raw -Force -ErrorAction SilentlyContinue

$args = @(
  '-y','-f','gdigrab','-framerate','25','-i','desktop','-t','32',
  '-c:v','libx264','-preset','veryfast','-crf','23','-pix_fmt','yuv420p',
  '-movflags','+faststart',$raw
)
$rec = Start-Process -FilePath $ff -ArgumentList $args -PassThru -WindowStyle Hidden
Write-Output ("recorder pid=" + $rec.Id)

# 0-16s: static grid already laid out (server 3 online, Alice, Bob/Carol)
Start-Sleep -Seconds 16

# 16s: abnormal disconnect - force-close Bob client; server cleans up and updates list
Stop-Process -Id $BOB_PID -Force -ErrorAction SilentlyContinue
Start-Sleep -Seconds 8

# 24s: git history console
$proj = "C:\Users\86134\Desktop\ChatRoomExperiment4"
$cmd = Start-Process cmd -ArgumentList '/k',"cd /d `"$proj`" && git log --oneline --graph --decorate" -PassThru
Start-Sleep -Seconds 2
$cmd.Refresh()
$ch = $cmd.MainWindowHandle
[RW]::ShowWindow($ch,9) | Out-Null
[RW]::MoveWindow($ch,640,0,640,520,$true) | Out-Null
$TOP=[IntPtr]0; $FLAGS=0x10 -bor 0x40
[RW]::SetWindowPos($ch,$TOP,640,0,640,520,$FLAGS) | Out-Null

# hold until recorder auto-stops at 32s
Start-Sleep -Seconds 8
Write-Output "done"
