@echo off
setlocal
cd /d "%~dp0.."
set "PLAYER=Windows\South\Binaries\Win64\South.exe"
if "%1"=="staged" set "PLAYER=Saved\StagedBuilds\Windows\South\Binaries\Win64\South.exe"
set "FLAGS=-unattended -NoSplash -RenderOffScreen -windowed -ForceRes -ResX=1600 -ResY=900 -NoScreenMessages -stdout -FullStdOutLogOutput"
if not exist "%PLAYER%" exit /b 2
if not exist QA mkdir QA
for %%n in (1 4 2 3) do (
  echo Starting %%n
  "%PLAYER%" %FLAGS% -SouthTest=%%n > "QA\release%%n.log" 2>&1
  if errorlevel 1 exit /b 3
  echo Finished %%n
)
findstr /c:"RULE VisualDrift PASS" QA\release1.log >nul || exit /b 4
findstr /c:"CONTROL FlightKey PASS" QA\release2.log >nul || exit /b 5
findstr /c:"END2END save PASS" QA\release4.log >nul || exit /b 6
findstr /c:"END2END next event PASS" QA\release4.log >nul || exit /b 7
findstr /c:" FAIL" QA\release?.log >nul && exit /b 8
echo RESULT 0
endlocal
