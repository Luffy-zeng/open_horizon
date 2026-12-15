@echo off
cd /d "%~dp0.."
call Tools\build.cmd
if not exist "Binaries\Win64\UnrealEditor-South.dll" exit /b 2
H:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe "%CD%\South.uproject" -run=cook -targetplatform=Windows -map=/Engine/Maps/Entry -unattended -nosplash -stdout -NoSound -RenderOffScreen -FullStdOutLogOutput
echo RESULT %ERRORLEVEL%
