@echo off
cd /d "%~dp0.."
if not exist QA\mesh\package\meshopt_simplifier.js "%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" Tools/fetchmesh.py
node Tools/pocket.mjs || exit /b 1
"%USERPROFILE%\.cache\codex-runtimes\codex-primary-runtime\dependencies\python\python.exe" -u Tools/pocket.py || exit /b 1
node Tools/plantlod.mjs || exit /b 1
echo RESULT %ERRORLEVEL%
