@echo off
setlocal
set "Editor=%USERPROFILE%\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%Editor%" (
  echo Unreal Engine 5.9 was not found in the expected folder.
  pause
  exit /b 1
)
start "" "%Editor%" "%~dp0CheeseRoll.uproject" -game -nosplash
