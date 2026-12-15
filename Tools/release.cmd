@echo off
setlocal
cd /d "%~dp0.."
if not exist "Saved\StagedBuilds\Windows\South\Content\Paks\South-Windows.pak" exit /b 2
robocopy "Saved\StagedBuilds\Windows" "Windows" /E /R:2 /W:1 /XF *.pdb Manifest_*.txt /XD Saved /NP /NFL /NDL
if errorlevel 8 exit /b 3
exit /b 0
