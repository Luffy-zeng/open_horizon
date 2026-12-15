@echo off
cd /d "%~dp0.."
call Tools\ueenv.cmd
call Tools\cook.cmd -iterate >QA\touchcook.log 2>&1
findstr /c:"RESULT 0" QA\touchcook.log >nul || exit /b 1
"Saved\StagedBuilds\Windows\South\Binaries\Win64\South.exe" -unattended -NoSplash -RenderOffScreen -windowed -ForceRes -ResX=1800 -ResY=810 -NoScreenMessages -SouthTest=6 -stdout -FullStdOutLogOutput
echo RESULT %ERRORLEVEL%
