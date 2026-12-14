@echo off
chcp 65001 >nul
title EPMO - Compilar los dos plugins
REM ============================================================
REM  Compila EPMO VOCAL CHAIN y EPMO MASTER, uno detras del otro.
REM  Requisitos: Visual Studio 2022 (C++), CMake, Git
REM ============================================================
setlocal
cd /d "%~dp0"

echo.
echo  Compilando 1 de 2: EPMO VOCAL CHAIN
echo  --------------------------------------------
call "epmo-vocal-chain\build-windows.bat"
if errorlevel 1 (
  echo  [ERROR] Fallo EPMO VOCAL CHAIN. Revisa el mensaje de arriba.
  pause
  exit /b 1
)

echo.
echo  Compilando 2 de 2: EPMO MASTER
echo  --------------------------------------------
call "epmo-master\build-windows.bat"
if errorlevel 1 (
  echo  [ERROR] Fallo EPMO MASTER. Revisa el mensaje de arriba.
  pause
  exit /b 1
)

echo.
echo  ============================================
echo   LOS DOS PLUGINS ESTAN LISTOS.
echo   Copia estas dos carpetas a C:\Program Files\Common Files\VST3\
echo     - epmo-vocal-chain\build-win\EPMOVocalChain_artefacts\Release\VST3\EPMO VOCAL CHAIN.vst3
echo     - epmo-master\build-win\EPMOMaster_artefacts\Release\VST3\EPMO MASTER.vst3
echo   Luego escanea los plugins en FL Studio o Cubase.
echo  ============================================
echo.
pause
