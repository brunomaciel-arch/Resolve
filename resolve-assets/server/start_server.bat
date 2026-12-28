@echo off
rem RESOLVE - abre o servidor dedicado no Windows e o reabre se ele cair / opens the dedicated server and reopens it after a crash
rem Ajustes / Settings: data\server.conf      Feche esta janela para encerrar / Close this window to stop
setlocal
cd /d "%~dp0"
title Resolve server
set PORT=29070
set SLOTS=16
set PUBLIC=1
set MAP=mp/ffa3
set RESTART_HOUR=5
if exist "data\server.conf" for /f "usebackq eol=# tokens=1,2 delims==" %%a in ("data\server.conf") do set "%%a=%%b"
set DED=2
if "%PUBLIC%"=="0" set DED=1

set MISS=
if not exist "openjkded.x86_64.exe" (
	echo Falta / Missing: openjkded.x86_64.exe  - vem no OpenJK-windows-x86_64.zip / it comes in OpenJK-windows-x86_64.zip
	set MISS=1
)
if not exist "base\assets0.pk3" (
	echo Falta / Missing: base\assets0.pk3  - ponha estes arquivos na pasta GameData do jogo / put these files in the game's GameData folder
	set MISS=1
)
if not exist "resolve\jampgamex86_64.dll" (
	echo Falta / Missing: resolve\jampgamex86_64.dll  - a pasta resolve do mod / the mod's resolve folder
	set MISS=1
)
if defined MISS (
	pause
	exit /b 1
)

rem aqui, e nao na chamada: o cmd corta "%~dp0" se ele termina em barra antes das aspas
set "DIR=%~dp0"
set "DIR=%DIR:~0,-1%"

:open
set DAY=
for /f %%d in ('powershell -NoProfile -Command "Get-Date -Format yyyy-MM-dd" 2^>nul') do set "DAY=%%d"
if defined DAY if not exist "data\backup\%DAY%" (
	mkdir "data\backup\%DAY%"
	copy /y "data\server.conf" "data\backup\%DAY%" >nul 2>nul
	copy /y "data\resolve\*.cfg" "data\backup\%DAY%" >nul 2>nul
	copy /y "data\resolve\rs_*.*" "data\backup\%DAY%" >nul 2>nul
	for /f "skip=14 delims=" %%o in ('dir /b /ad /o-n "data\backup" 2^>nul') do rd /s /q "data\backup\%%o"
)
openjkded.x86_64.exe +set dedicated %DED% +set fs_basepath "%DIR%" +set fs_homepath "%DIR%\data" +set fs_game resolve +set net_port %PORT% +set sv_maxclients %SLOTS% +set rs_restartHour %RESTART_HOUR% +exec server.cfg +map %MAP%
echo.
echo O servidor fechou. Reabre em 5 segundos; feche esta janela para nao reabrir.
echo The server closed. Reopening in 5 seconds; close this window to stop.
ping -n 6 127.0.0.1 >nul
goto open
