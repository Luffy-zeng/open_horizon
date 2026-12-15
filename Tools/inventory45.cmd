@echo off
cd /d "%~dp0.."
set PYTHONUTF8=1
H:\Blender\blender.exe -b -t 5 --factory-startup --disable-autoexec "%CD%\..\map\Campus_Heritage\v45\SYSU_South_v45.blend" --python-exit-code 1 -P Tools/inventory45.py
echo RESULT %ERRORLEVEL%
