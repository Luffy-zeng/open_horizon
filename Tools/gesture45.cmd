@echo off
cd /d "%~dp0.."
call Tools\ueenv.cmd
set "JAVA_TOOL_OPTIONS=-Xmx300m -XX:+UseSerialGC"
set "b=%ANDROID_HOME%\build-tools\36.0.0"
set "jar=%ANDROID_HOME%\platforms\android-36\android.jar"
cd /d QA\gesture45
"%JAVA_HOME%\bin\javac.exe" -classpath "%jar%" -d . ..\Gesture45.java || exit /b 1
call "%b%\d8.bat" --min-api 28 --lib "%jar%" --output . cn\southcircuit\gesturetest\Gesture45.class || exit /b 1
"%b%\aapt.exe" package -f -M AndroidManifest.xml -I "%jar%" -F test-ui.apk || exit /b 1
"%b%\aapt.exe" add test-ui.apk classes.dex || exit /b 1
call "%b%\apksigner.bat" sign --ks "%USERPROFILE%\.android\debug.keystore" --ks-key-alias androiddebugkey --ks-pass pass:android --out gesture-qa.apk test-ui.apk
echo RESULT %ERRORLEVEL%
