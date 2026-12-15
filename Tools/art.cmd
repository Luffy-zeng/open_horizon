@echo off
cd /d "%~dp0.."
H:\UE\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe "%CD%\South.uproject" -run=pythonscript -script="%CD%\Tools\art.py" -AllowCommandletRendering -unattended -nosplash -RenderOffScreen -NoSound -stdout -FullStdOutLogOutput
echo RESULT %ERRORLEVEL%
