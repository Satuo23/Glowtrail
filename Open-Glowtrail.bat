@echo off
setlocal EnableExtensions
rem Builds the Unreal editor target, then opens the editor or a standalone play session.
rem Optional arguments: the installed UE 5.5 folder, then "play".
if not "%~1"=="" set "UE_ROOT=%~1"
if not defined UE_ROOT set "UE_ROOT=%ProgramFiles%\Epic Games\UE_5.5"
if not exist "%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" goto ask
goto check
:ask
echo I could not find Unreal Engine 5.5 at "%UE_ROOT%".
set "UE_ROOT="
set /p "UE_ROOT=Paste the folder containing the UE 5.5 Engine directory: "
if not defined UE_ROOT goto missing
set "UE_ROOT=%UE_ROOT:"=%"
:check
set "BUILDER=%UE_ROOT%\Engine\Build\BatchFiles\Build.bat"
set "EDITOR=%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor.exe"
set "GAMEFILE=%~dp0Glowtrail.uproject"
if not exist "%EDITOR%" goto missing
if not exist "%BUILDER%" goto missing
if not exist "%GAMEFILE%" goto incomplete
if not exist "%~dp0Content\Trail\sky.png" goto incomplete
if not exist "%~dp0Content\Trail\sounds.bin" goto incomplete
echo Building GlowtrailEditor for 64-bit Windows...
call "%BUILDER%" GlowtrailEditor Win64 Development -Project="%GAMEFILE%" -WaitMutex
if errorlevel 1 goto failed
if /I "%~2"=="play" goto play
echo Click Play in Unreal. The level is empty until play starts.
start "" "%EDITOR%" "%GAMEFILE%"
exit /b 0
:play
start "" "%EDITOR%" "%GAMEFILE%" -game -windowed -ResX=1440 -ResY=810
exit /b 0
:incomplete
echo Extract the entire ZIP into a regular folder before opening Glowtrail.
goto problem
:missing
echo Install Unreal Engine 5.5 or select the folder that contains Engine.
goto problem
:failed
echo The C++ module could not build. Check the first build error above.
echo Check that Visual Studio 2022 includes Game development with C++ and a Windows SDK.
:problem
pause
exit /b 1
