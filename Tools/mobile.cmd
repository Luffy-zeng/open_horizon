@echo off
setlocal
cd /d "%~dp0.."
call Tools\ueenv.cmd
call H:\UE\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat BuildCookRun -project="%CD%\South.uproject" -platform=Android -cookflavor=ASTC -clientconfig=Development -build -cook -stage -pak -compressed -skipiostore -package -archive -archivedirectory="%CD%\Saved\Mobile" -unattended -nop4 -utf8output -nocompileuat %*
echo RESULT %ERRORLEVEL%
