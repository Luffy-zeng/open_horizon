@echo off
setlocal
cd /d "%~dp0.."
set "ANDROID_AVD_HOME=%CD%\QA\avd"
set "ANDROID_USER_HOME=%CD%\QA\avd-user"
set "ANDROID_HOME=H:\my_proj\game_test\my_remote\.tools"
set "ANDROID_SDK_ROOT=%ANDROID_HOME%"
set "PATH=H:\UE\Android\SDK\platform-tools;%PATH%"
adb start-server
"%ANDROID_HOME%\emulator\emulator.exe" -avd Campus -no-window -no-audio -no-snapshot -no-boot-anim -no-metrics -port 5584 -gpu host %*
