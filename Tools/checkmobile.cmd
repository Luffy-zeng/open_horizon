@echo off
cd /d "%~dp0.."
robocopy Saved\StagedBuilds\Windows QA\mobile-preview /E /R:1 /W:1 /XF *.pdb /XD Saved /NFL /NDL /NP >nul
if errorlevel 8 exit /b 1
copy /Y Binaries\Win64\South.exe QA\mobile-preview\South\Binaries\Win64\South.exe >nul
robocopy Content\Pocket QA\mobile-preview\South\Content\Pocket /E /R:1 /W:1 /NFL /NDL /NP >nul
if errorlevel 8 exit /b 2
"QA\mobile-preview\South\Binaries\Win64\South.exe" -unattended -NoSplash -RenderOffScreen -windowed -ForceRes -ResX=1800 -ResY=810 -NoScreenMessages -SouthTouch -SouthTest=%1 -stdout -FullStdOutLogOutput
echo RESULT %ERRORLEVEL%
