@echo off
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul
set "PATH=C:\Qt\6.7.3\msvc2019_64\bin;%PATH%"
cd /d C:\Users\86134\Desktop\ChatRoomExperiment4
qmake ChatRoom.pro
nmake
