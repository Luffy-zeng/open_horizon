@echo off
cd /d "%~dp0.."
call H:\UE\UE_5.9\Engine\Build\BatchFiles\Build.bat SouthEditor Win64 Development -project="%CD%\South.uproject" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=6
echo RESULT %ERRORLEVEL%
