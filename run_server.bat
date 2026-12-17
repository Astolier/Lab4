@echo off
chcp 65001 >nul
setlocal
set "QT_BIN=D:\Qt\5.12.11\mingw73_64\bin"
set "PATH=%QT_BIN%;%PATH%"
set "EXE=%~dp0build-lab5-Desktop_Qt_5_12_11_MinGW_64_bit-Debug\ChatServer\debug\ChatServer.exe"
if not exist "%EXE%" set "EXE=%USERPROFILE%\Documents\build-lab5-Desktop_Qt_5_12_11_MinGW_64_bit-Debug\ChatServer\debug\ChatServer.exe"
if not exist "%EXE%" set "EXE=%~dp0ChatServer\debug\ChatServer.exe"
if not exist "%EXE%" (
    echo [x] ChatServer.exe not found. Build it in Qt Creator first.
    pause
    exit /b 1
)
start "" "%EXE%"