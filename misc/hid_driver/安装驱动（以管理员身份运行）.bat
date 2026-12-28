@echo off
chcp 65001
title 安装旧版 DD HID 驱动 (60400)
cls

if exist "%~dp0hid.72000.dll" (
    echo 检测到新版 HID DLL：hid.72000.dll
    echo 本脚本只用于旧版 ddhid60400 驱动，不能用于新版驱动。
    echo 请使用新版 DD 官方压缩包中配套的 HID 驱动安装程序。
    pause
    exit /b 2
)

if not exist "%~dp0ddc.exe" (
    echo 找不到旧版驱动安装工具 ddc.exe。
    pause
    exit /b 1
)

if not exist "%~dp0ddhid60400.inf" (
    echo 找不到旧版驱动文件 ddhid60400.inf。
    pause
    exit /b 1
)

echo 接下来的弹窗请点击 OK
cd /d "%~dp0"
.\ddc.exe -i
