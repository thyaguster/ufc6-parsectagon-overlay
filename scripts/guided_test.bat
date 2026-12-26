@echo off
rem Double-click to start the guided overlay test. Reports go to .build\guided-test.
title Overlay guided test
cd /d "%~dp0.."
where python >nul 2>nul
if errorlevel 1 (
  echo Python was not found. Install it from python.org and tick "Add python.exe to PATH".
  pause
  exit /b 1
)
echo The test window is open. You can minimize this one.
python "%~dp0guided_test.py" %*
if errorlevel 1 (
  echo.
  echo The test stopped with a problem. The text above says why.
  pause
)
