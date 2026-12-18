@echo off
rem Broken Sky - modo online local: sobe um servidor neste PC e entra nele com um heroi.
rem Uso:  jogar_online.bat                         (Saelis, elfo mago)
rem       jogar_online.bat Vaenor,orc,m,cl_knight  (outro heroi: Nome,raca,sexo,classe)
rem       jogar_online.bat Vaenor,orc,m,cl_knight cliente
rem           (so um segundo cliente, com o servidor ja no ar por outra janela deste bat)
rem Ao fechar o jogo, o servidor que este bat subiu e encerrado.
rem O servidor e o cliente sobem com -BSNetTests: o painel de admin (F1) abre online e o servidor
rem aceita os comandos de teste de qualquer cliente. So para uso local (127.0.0.1).
setlocal
if not defined BROKEN_SKY_ENGINE set "BROKEN_SKY_ENGINE=C:\Users\WEMADE\Epic Games\UE_5.9"
set "BIN=%BROKEN_SKY_ENGINE%\Engine\Binaries\Win64"
set "PROJECT=%~dp0game\BrokenSky.uproject"
set "PORT=7777"
set "HERO=%~1"
if "%HERO%"=="" set "HERO=Saelis,light_elf,m,cl_mage"
if not exist "%BIN%\UnrealEditor.exe" (
    echo Nao achei o Unreal em "%BROKEN_SKY_ENGINE%". Ajuste BROKEN_SKY_ENGINE.
    pause
    exit /b 1
)
set "OWN_SERVER="
if /i "%~2"=="cliente" goto client
netstat -an -p UDP | find ":%PORT% " >nul
if not errorlevel 1 (
    echo Ja ha um servidor na porta %PORT%: entrando nele.
    goto client
)
echo Subindo o servidor (janela "Broken Sky servidor")...
start "Broken Sky servidor" /min "%BIN%\UnrealEditor-Cmd.exe" "%PROJECT%" /Game/BrokenSky/Maps/L_Zone -server -log -NullRHI -nosound -unattended -port=%PORT% -multihome=127.0.0.1 -culture=en -BSNetTests
set "OWN_SERVER=1"
echo Esperando o servidor carregar a zona (um a tres minutos)...
:wait
ping -n 4 127.0.0.1 >nul
tasklist /FI "WINDOWTITLE eq Broken Sky servidor*" 2>nul | find /i "UnrealEditor-Cmd" >nul
if errorlevel 1 (
    echo O servidor fechou antes de ficar pronto.
    pause
    exit /b 1
)
netstat -an -p UDP | find ":%PORT% " >nul
if errorlevel 1 goto wait
echo Servidor no ar.
:client
echo Entrando com %HERO%. Feche o jogo para terminar.
start "" /wait "%BIN%\UnrealEditor.exe" "%PROJECT%" 127.0.0.1:%PORT% -game -windowed -ResX=1600 -ResY=900 -culture=en -log -BSNetTests -BSHero=%HERO%
if defined OWN_SERVER (
    echo Encerrando o servidor...
    taskkill /FI "WINDOWTITLE eq Broken Sky servidor*" /IM UnrealEditor-Cmd.exe /F >nul 2>&1
)
endlocal
