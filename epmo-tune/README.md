# EPMO TUNE PRO

Corrector de afinación vocal de **EPMO ENTERTAINMENT USA** — VST3 + Standalone
para Windows (FL Studio, Cubase, Studio One). Motor DSP propio EPMO,
distribución de controles aprobada por Jorge el 14 dic 2026 (barra superior
Tracking/Input Type/Key/Scale/Auto-Graph/Modern-Classic/Harmony/Formant/
Transpose/Detune/Mix; medidor central; Retune Speed/Flex Tune a la izquierda;
Natural Vibrato/Humanize a la derecha; Advanced; teclado Bypass/Remove/Latch),
acabado de equipo real: gris cepillado, negro, plateado, rojo EPMO, ojo fiel
sin deformar, sin iconos de Wi-Fi/batería ni datos de fábrica.

Especificación completa: `../epmo-plugins-catalogo/EPMO-TUNE-especificacion.md`.

**Prioridad máxima (Jorge, 14 dic 2026):** primer plugin a instalar, usar y
vender de la línea EPMO. Instalador Windows en `installer/` y plan de paquete
de venta con licencia de por vida en `PAQUETE-VENTA.md` (precio sin definir,
lo pone Jorge).

## Qué hace (v1)
- Corrección en tiempo real: Retune Speed en ms (0–400), Amount, Flex Tune
  (tolerancia expresiva), Humanize (por duración de nota), Modern/Classic.
- Key/Scale (mayor, menor, modos, pentatónicas, cromática, custom) con
  teclado C2–C6 nota por nota: Bypass (exenta) / Remove (fuera de destino).
- Tracking e Input Type (Soprano/Alto-Tenor/Baritone-Bass/Instrument) con
  Learn; Auto Key propone tonalidad desde el histograma (confirma el usuario).
- Formant, Throat, Transpose ±12, Detune referencia 432–444 Hz, Mix.
- Natural Vibrato −100..+100. Harmony Player (intervalo) y Doubler básicos.
- Latency Mode: Recording (ventana corta) / Mix HQ (ventana larga), con la
  latencia reportada al DAW y mostrada en Advanced.
- Presets por género propios de EPMO. Graph Mode muestra la curva en vivo;
  la edición por nota y armonías a 4 voces son v2 (ver especificación).
- Silencio exacto sin señal y rampa anti-chasquido al entrar la voz,
  verificados por tests offline.

## Compilar
Local (Linux/Windows con CMake; JUCE local en `JUCE/` o descargado):
```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
./build/EPMOTuneProTest_artefacts/Release/EPMOTuneProTest   # tests DSP
```
Windows en la nube: workflow en `.github/workflows/build-windows.yml`,
pensado para el repo `epmo-entertainment-usa/epmo-plugins` (proyecto en
`epmo-tune/`); sube el ZIP con el `.vst3` y el Standalone como artefacto.

## Instalar (Windows)
Copiar `EPMO TUNE PRO.vst3` a `C:\Program Files\Common Files\VST3\` y
reescanear plugins en el DAW. El Standalone `EPMO TUNE PRO.exe` se abre
directo para probar en tiempo real con micrófono (usar auriculares).
