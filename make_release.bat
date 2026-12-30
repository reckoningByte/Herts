@echo off
rem Packs the game for a friend: x64\Herts.zip
rem First build the project in Visual Studio with the "Release" and "x64" settings
cd /d "%~dp0"
set OUT=x64\Herts

if not exist x64\Release\tanksGame.exe (
    echo Build the Release x64 version in Visual Studio first.
    pause
    exit /b 1
)

if exist "%OUT%" rmdir /s /q "%OUT%"
mkdir "%OUT%"
copy /y x64\Release\tanksGame.exe "%OUT%\Herts.exe" >nul
copy /y *.png "%OUT%" >nul
copy /y *.wav "%OUT%" >nul
copy /y arial.ttf "%OUT%" >nul
for %%M in (graphics window system audio network) do copy /y sfml-%%M-3.dll "%OUT%" >nul

rem Visual C++ runtime, so the friend does not have to install it
for %%F in (vcruntime140.dll vcruntime140_1.dll msvcp140.dll) do copy /y "%SystemRoot%\System32\%%F" "%OUT%" >nul

if exist x64\Herts.zip del x64\Herts.zip
powershell -NoProfile -Command "Compress-Archive -Path '%OUT%' -DestinationPath 'x64\Herts.zip'"
echo Done: x64\Herts.zip
pause
