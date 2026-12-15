@echo off
setlocal
cd /d "%~dp0.."
call Tools\ueenv.cmd
if not exist QA mkdir QA
call H:\UE\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat Turnkey -command=VerifySdk -platform=Android -project="%CD%\South.uproject" -unattended -nocompile -nocompileuat >QA\sdk-status.log 2>&1
set "BUILD_CODE=%ERRORLEVEL%"
type QA\sdk-status.log
if not "%BUILD_CODE%"=="0" exit /b %BUILD_CODE%
findstr /c:"Android: (Status=Valid," QA\sdk-status.log >nul || exit /b 1
echo RESULT %ERRORLEVEL%
