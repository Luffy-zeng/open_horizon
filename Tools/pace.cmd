@echo off
cd /d "%~dp0.."
call Tools\build.cmd > QA\compile.log 2>&1
findstr /c:"RESULT 0" QA\compile.log > nul || exit /b 1
H:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe "%CD%\South.uproject" -game -unattended -NoSplash -RenderOffScreen -nullrhi -NoSound -SouthTest=3 -stdout -FullStdOutLogOutput
echo RESULT %ERRORLEVEL%
