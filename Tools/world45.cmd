@echo off
cd /d "%~dp0.."
set PYTHONUTF8=1
H:\Project\conda\python.exe -u Tools/world.py || exit /b 1
call Tools\pocket.cmd
