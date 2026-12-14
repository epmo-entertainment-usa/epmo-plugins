# EPMO VOCAL CHAIN v1

Plugin de cadena vocal profesional de **EPMO ENTERTAINMENT USA**, en un solo VST3
(también Standalone). Interfaz negra/blanca/roja estilo EPMO.

## Cadena (en orden)

1. **Entrada** (ganancia)
2. **Preamp**: saturación con Drive, Tono y Salida
3. **Micrófono**: perfiles genéricos de emulación (Condensador Brillante, Condensador
   Cálido, Dinámico, Cinta, Neutro) con Cantidad. Sin marcas comerciales.
4. **Puerta de ruido** (umbral/release)
5. **De-Esser** (frecuencia/cantidad)
6. **EQ paramétrico**: paso alto, graves, medios (frecuencia/Q), agudos
7. **Compresor**: umbral, ratio, ataque, release, makeup
8. **Autotune**: detector de pitch propio (autocorrelación) + pitch shift granular
   hacia la nota de la tonalidad/escala elegida (mayor/menor/cromática), con
   Cantidad y Velocidad. Muestra Hz detectados y corrección en cents.
9. **Delay** (tiempo/feedback/mezcla) y **Reverb** (tamaño/damp/mezcla)
10. **RISER (reverb invertida)**: captura los últimos compases de audio entrante,
    aplica reverb, lo invierte con fundido creciente y lo deja listo para la
    entrada del tema. Longitud 1/2–4 compases sincronizada al tempo del DAW
    (BPM manual de respaldo), Size, Tone, Width, Tremolo, Low Cut, Output,
    fuente VOCAL/INSTRUMENT, forma de onda visible, **CAPTURE**, **PREVIEW**,
    **EXPORT WAV** y **DRAG TO DAW** (arrastra el WAV generado al DAW).
11. **Limitador** de salida (techo) y **Master**

Cada módulo tiene bypass. El estado se guarda con el proyecto del DAW
(parámetros automatizables). Logo EPMO incorporado en la esquina de la
interfaz, VU con aguja, tornillos de rack y teclado de escala con la nota
detectada en grande, todo con identidad EPMO negro/blanco/ojo rojo/plateado.

## Sabores y módulos añadidos (referencias de Jorge, sin marcas)
- **Sabor de consola**: Británica (EQ precisa), Americana (EQ con carácter),
  Vintage Cálida (saturación de tubo, EQ suave), Neutro.
- **Compresor por tipo**: FET rápido (con «Todo a la vez»), Óptico suave,
  VCA limpio. **EQ antes/después del compresor**, inversor de fase, pad -20.
- **Micrófonos**: 10 perfiles genéricos (incl. Condensador Vintage, Tubo
  Clásico/Vintage, Dinámico Broadcast, Condensador Moderno) + patrón polar
  simulado cardioide/omni/figura-8.
- **LIMPIEZA**: anti-zumbido 50/60 Hz con armónicos + reducción de ruido.
- **STUTTER**: captura compartida con el riser; repeticiones sincronizadas
  (1/4, 1/8, 1/16, 1/32, tresillos), pitch, paneo alterno, fundido;
  CAPTURE/PREVIEW/DRAG TO DAW igual que el riser.
- **Doubler**, **delay sabor Cinta** (wow/flutter + saturación), **reverb por
  sabores** (Sala/Placa/Cámara/Hall Grande), **ducking de FX**, **EQ Pasivo
  Vintage** (boost+atten en graves) y vista **MACRO** (Color/Comprimir/Aire/FX).

## Mejoras frente a comprar cada emulación por separado
Todo en un solo plugin (consola + micrófono + dinámica + autotune + riser +
stutter + limpieza), interfaz en español, flujo capturar/arrastrar integrado
y medidores claros, sin pagar cada módulo aparte.

## Acabado visual v1
Panel gris cepillado con degradado y líneas de cepillado, knobs metálicos
dibujados con luz, sombra, escala y arco rojo de valor, interruptores
metálicos, VU cálido con aguja, tornillos de rack en esquinas y logo EPMO
en esquina sin deformar, siguiendo las imágenes objetivo de equipo real de
Jorge. Queda para refinar: texturas fotográficas por sección, serigrafía
detallada y distribución fija tipo rack en vez de rejilla con scroll.

## v2 documentada (diseño listo, no en v1)
Presets por género y por sección, modo grabación/mezcla, learn automático de
zumbido, selector visual de fragmento en la forma de onda del stutter y
**EPMO SYNTH** (sintetizador wavetable de 3 osciladores) como plugin
instrumento hermano del paquete.

## Compilar

### Windows (lo que usa Jorge)
Requisitos: Visual Studio 2022 con C++, CMake 3.22+, Git.
Doble clic en `build-windows.bat` (clona JUCE si falta y compila Release x64).
El VST3 queda en `build-win\EPMOVocalChain_artefacts\Release\VST3\`.

### Linux
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
./build/EPMOVocalChainTest_artefacts/Release/EPMOVocalChainTest
```

## Instalar el VST3 en Windows
Copia `EPMO VOCAL CHAIN.vst3` a `C:\Program Files\Common Files\VST3\` y
re-escanea los plugins en tu DAW (FL Studio: Options → Manage plugins → Find more).

## Limitaciones honestas de esta v1
- El autotune es una implementación propia sencilla (autocorrelación + pitch
  shift granular): funciona y mueve el tono a la escala, pero no iguala la
  transparencia de un corrector comercial; en voces con mucho vibrato o
  consonantes puede producir artefactos. Latencia declarada: 2048 muestras.
- La emulación de micrófono/preamp es modelado por EQ/saturación genérico,
  no una medición de un micrófono real concreto.
- DRAG TO DAW exporta un WAV temporal y lo arrastra; algunos DAW aceptan el
  arrastre solo soltando sobre la playlist/arrange. EXPORT WAV siempre funciona.
- Sin presets de fábrica todavía (el estado del DAW sí se guarda).
- Formatos: VST3 + Standalone. Sin AU (Mac) ni AAX (Pro Tools) en esta v1.
