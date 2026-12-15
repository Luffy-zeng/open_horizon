@echo off
cd /d "%~dp0.."
call Tools\ueenv.cmd
cd QA\gradle-probe
call H:\UE\UE_5.9\Engine\Build\Android\Java\gradle\gradlew.bat --no-daemon --max-workers=4 probe
echo RESULT %ERRORLEVEL%
