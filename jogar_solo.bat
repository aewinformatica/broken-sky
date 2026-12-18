@echo off
rem Broken Sky - modo solo: abre o jogo na zona (L_Zone), sem servidor.
rem O motor: a variavel BROKEN_SKY_ENGINE, ou a instalacao padrao deste PC.
setlocal
if not defined BROKEN_SKY_ENGINE set "BROKEN_SKY_ENGINE=C:\Users\WEMADE\Epic Games\UE_5.9"
set "EDITOR=%BROKEN_SKY_ENGINE%\Engine\Binaries\Win64\UnrealEditor.exe"
if not exist "%EDITOR%" (
    echo Nao achei o Unreal em "%BROKEN_SKY_ENGINE%". Ajuste BROKEN_SKY_ENGINE.
    pause
    exit /b 1
)
start "" "%EDITOR%" "%~dp0game\BrokenSky.uproject" /Game/BrokenSky/Maps/L_Zone -game -windowed -ResX=1600 -ResY=900 -culture=en -log
endlocal
