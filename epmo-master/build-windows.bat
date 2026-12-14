@echo off
chcp 65001 >nul
title EPMO MASTER - Compilar para Windows
REM ============================================================
REM  EPMO MASTER - Compilacion Windows x64 (VST3)
REM  Requisitos: Visual Studio 2022 (C++), CMake, Git
REM  JUCE se comparte desde ..\epmo-vocal-chain\JUCE
REM  Solo doble clic. Al final te dice donde quedo el .vst3
REM ============================================================
setlocal
cd /d "%~dp0"

echo.
echo  ============================================
echo   EPMO MASTER - compilando para Windows
echo  ============================================
echo.

where git >nul 2>nul
if errorlevel 1 (
  echo  [ERROR] No se encontro Git.
  echo  Instala Git desde https://git-scm.com/download/win
  echo  y vuelve a dar doble clic en este archivo.
  pause
  exit /b 1
)

where cmake >nul 2>nul
if errorlevel 1 (
  echo  [ERROR] No se encontro CMake.
  echo  Instala CMake desde https://cmake.org/download/
  echo  IMPORTANTE: marca "Add CMake to the system PATH".
  echo  Luego cierra esta ventana y vuelve a dar doble clic.
  pause
  exit /b 1
)

if not exist "..\epmo-vocal-chain\JUCE\CMakeLists.txt" (
  echo  Descargando JUCE por primera vez, espera unos minutos...
  git clone --depth 1 https://github.com/juce-framework/JUCE.git ..\epmo-vocal-chain\JUCE
  if errorlevel 1 (
    echo  [ERROR] No se pudo descargar JUCE. Revisa tu internet.
    pause
    exit /b 1
  )
)

echo  Preparando el proyecto...
cmake -S . -B build-win -G "Visual Studio 17 2022" -A x64
if errorlevel 1 (
  echo.
  echo  [ERROR] CMake no pudo preparar el proyecto.
  echo  Revisa que Visual Studio 2022 tenga instalada la carga
  echo  "Desarrollo de escritorio con C++".
  pause
  exit /b 1
)

echo.
echo  Compilando... la primera vez tarda varios minutos.
cmake --build build-win --config Release -j
if errorlevel 1 (
  echo.
  echo  [ERROR] La compilacion fallo. Lee el mensaje de arriba.
  pause
  exit /b 1
)

echo.
echo  ============================================
echo   LISTO. Tu plugin quedo aqui:
echo   build-win\EPMOMaster_artefacts\Release\VST3\EPMO MASTER.vst3
echo.
echo   Copia esa carpeta "EPMO MASTER.vst3" a:
echo   C:\Program Files\Common Files\VST3\
echo   y luego escanea los plugins en FL Studio o Cubase.
echo  ============================================
echo.
pause
