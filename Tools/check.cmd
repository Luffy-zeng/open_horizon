@echo off
cd /d "%~dp0.."
call Tools\build.cmd > QA\compile.log 2>&1
findstr /c:"RESULT 0" QA\compile.log > nul || exit /b 1
call Tools\preview.cmd %*
