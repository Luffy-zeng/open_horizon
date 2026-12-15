@echo off
setlocal
cd /d "%~dp0.."
call Tools\ueenv.cmd
python Tools\distribution.py
exit /b %ERRORLEVEL%
