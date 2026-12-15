@echo off
cd /d "%~dp0.."
call Tools\ueenv.cmd
call sdkmanager.bat --sdk_root="%ANDROID_HOME%" --list_installed
call sdkmanager.bat --sdk_root="%ANDROID_HOME%" "platforms;android-36" "build-tools;36.0.0" "ndk;27.2.12479018" "cmake;3.22.1" "platform-tools"
echo RESULT %ERRORLEVEL%
