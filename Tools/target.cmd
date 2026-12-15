@echo off
cd /d "%~dp0.."
call H:\UE\UE_5.9\Engine\Build\BatchFiles\Build.bat South Win64 Development -project="%CD%\South.uproject" -WaitMutex -MaxParallelActions=5
echo RESULT %ERRORLEVEL%
