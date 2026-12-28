@echo off
setlocal
set "UE=E:\Epicgames\UE_5.9\Engine"
set "Project=%~dp0..\LostScore\LostScore\LostScore.uproject"
call "%UE%\Build\BatchFiles\Build.bat" LostScoreEditor Win64 DebugGame "-Project=%Project%" -WaitMutex -MaxParallelActions=4 -NoHotReloadFromIDE
if errorlevel 1 (
    pause
    exit /b 1
)
"%UE%\Binaries\Win64\UnrealEditor-Win64-DebugGame.exe" "%Project%" -debug -game -ArmoryPractice -windowed -ResX=1280 -ResY=720 -nosplash -NoLiveCoding -ModelContextProtocolPort=8164
