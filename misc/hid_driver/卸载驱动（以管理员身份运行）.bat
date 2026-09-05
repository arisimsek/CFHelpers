@echo off
chcp 65001
title 卸载驱动
cls

echo 接下来的弹窗请点击 OK

cd /d "%~dp0"
.\ddc.exe /u

