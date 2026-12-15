@echo off
cd /d "%~dp0.."
H:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe "%CD%\South.uproject" -game -unattended -NoSplash -RenderOffScreen -windowed -ForceRes -ResX=1440 -ResY=810 -NoSound -NoScreenMessages -SouthTest=1 -stdout -FullStdOutLogOutput %*
echo RESULT %ERRORLEVEL%
