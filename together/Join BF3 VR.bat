@echo off
rem BF3 VR Multiplayer: join a private Venice Unleashed server in VR. README-MULTIPLAYER.txt says the rest.
title BF3 VR Multiplayer
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0join.ps1" %*
exit /b %errorlevel%
