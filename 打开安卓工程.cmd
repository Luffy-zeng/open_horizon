@echo off
setlocal
cd /d "%~dp0"
call Tools\ueenv.cmd
start "" "H:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%CD%\South.uproject"
