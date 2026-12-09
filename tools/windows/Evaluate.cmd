@echo off
rem UXUI-Extreme: launch the isolated Windows Sandbox evaluator only.
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Evaluate.ps1"
if errorlevel 1 pause
