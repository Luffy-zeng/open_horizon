@echo off
cd /d "%~dp0.."
"Saved\StagedBuilds\Windows\South\Binaries\Win64\South.exe" -unattended -NoSplash -RenderOffScreen -windowed -ForceRes -ResX=1600 -ResY=900 -NoScreenMessages -SouthTest=%1 -stdout -FullStdOutLogOutput
echo RESULT %ERRORLEVEL%
