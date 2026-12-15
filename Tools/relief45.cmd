@echo off
cd /d "%~dp0.."
set PYTHONUTF8=1
H:\Project\conda\python.exe -u Tools/relief45.py
echo RESULT %ERRORLEVEL%
