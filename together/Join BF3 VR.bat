@echo off
rem BF3 VR together: join a private Venice Unleashed server in VR. README-TOGETHER.txt says the rest.
title BF3 VR together
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0join.ps1" %*
exit /b %errorlevel%
