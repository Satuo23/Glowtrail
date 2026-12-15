@echo off
setlocal
rem Usage: Tools\Package-Windows.bat "C:\Program Files\Epic Games\UE_5.5"
if not "%~1"=="" set "UE_ROOT=%~1"
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.5"
set "SCRIPTS=%UE_ROOT%\Engine\Build\BatchFiles"
if not exist "%SCRIPTS%\RunUAT.bat" (
  echo Pass the folder containing the installed UE 5.5 Engine directory.
  exit /b 1
)
for %%I in ("%~dp0..") do set "ROOT=%%~fI"
set "GAME=%ROOT%\Glowtrail.uproject"
call "%SCRIPTS%\Build.bat" GlowtrailEditor Win64 Development -Project="%GAME%" -WaitMutex
if errorlevel 1 exit /b 1
call "%SCRIPTS%\RunUAT.bat" BuildCookRun -project="%GAME%" -noP4 -platform=Win64 -clientconfig=Development -build -cook -map=/Engine/Maps/Entry -stage -pak -archive -archivedirectory="%ROOT%\Builds" -utf8output
exit /b %errorlevel%
