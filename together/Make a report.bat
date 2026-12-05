@echo off
rem BF3 VR together: zip this folder's logs for the host after a test, private things taken out (session-report.ps1 says what).
title BF3 VR together - report
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0session-report.ps1" %*
pause
