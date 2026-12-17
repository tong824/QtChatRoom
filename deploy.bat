@echo off
set "PATH=C:\Qt\6.7.3\msvc2019_64\bin;%PATH%"
cd /d C:\Users\86134\Desktop\ChatRoomExperiment4
windeployqt --no-translations server\release\ChatServer.exe
windeployqt --no-translations client\release\ChatClient.exe
