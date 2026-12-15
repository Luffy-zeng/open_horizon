@echo off
cd /d "%~dp0.."
set "NO_PROXY=localhost,127.0.0.1,[::1],::1"
set "DOTNET_SYSTEM_NET_HTTP_USEPROXY=false"
call H:\UE\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat BuildCookRun -project="%CD%\South.uproject" -platform=Win64 -clientconfig=Development -build -cook -stage -pak -skipiostore -package -nop4 -utf8output -unattended -noP4 %*
echo RESULT %ERRORLEVEL%
