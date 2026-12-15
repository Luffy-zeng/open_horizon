@echo off
cd /d "%~dp0.."
set PYTHONUTF8=1
"%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" -u Tools\checkpanel45.py %*
echo RESULT %ERRORLEVEL%
