@echo off
cd /d "%~dp0.."
call Tools\ueenv.cmd
set PYTHONUTF8=1
"%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" -u Tools\apkcheck.py %*
echo RESULT %ERRORLEVEL%
