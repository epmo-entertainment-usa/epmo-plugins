# EPMO MASTER v1

Plugin de masterización de **EPMO ENTERTAINMENT USA** (paquete EPMO, junto a
EPMO VOCAL CHAIN), en un solo VST3 (también Standalone). Interfaz
negra/blanca/roja con medidores grandes.

## Medición
- **LUFS** integrado, de corto plazo (3 s) y momentáneo (400 ms), ponderación K
  aproximada BS.1770.
- **True Peak** (estimación por interpolación 4x entre muestras), pico de
  muestra, **crest/PSR**, **correlación de fase** y balance estéreo.
- **Objetivo por destino**: Streaming -14 LUFS, Club/EDM -8, CD -9,
  Streaming -16, con indicador de cuántos dB faltan/sobran.

## Cadena (en orden)
1. Ganancia de entrada
2. **EQ de mastering**: paso alto + graves/medios/agudos suaves
3. **Compresor de bus** (glue): umbral/ratio/ataque/release/makeup
4. **Compresor multibanda** 3 bandas (200 Hz / 3 kHz) con cantidad y
   ganancia por banda
5. **Excitador**/saturación suave
6. **Imagen estéreo**: ancho + mono en graves (frecuencia ajustable)
7. **ESPACIAL 3D**: amplitud envolvente con reflexiones tempranas cruzadas y
   profundidad. No es Dolby Atmos (eso exige renderizador y licencia Dolby,
   imposible en un VST3 estéreo); es espacialidad estéreo genérica.
8. **Limitador True Peak**: drive + techo ajustable en dBTP
9. Salida

Logo EPMO incorporado en la esquina de la interfaz y tornillos de rack,
identidad EPMO negro/blanco/ojo rojo/plateado, sin logos de otras marcas.

## Añadidos (referencias de Jorge, sin marcas)
- **Saturación de cinta** con cantidad ajustable.
- **Compresor de bus por sabor** FET/óptico/VCA con **sidechain filtrado**
  (frecuencia ajustable, para que el bombo no bombee).
- **EQ dinámico**: atenúa una banda solo cuando sobresale.
- **Comprobaciones de escucha**: Mono, Teléfono, Coche, Auriculares
  (simulaciones de monitoreo; vuelve a Normal antes de exportar) y nivel de
  referencia.

## Mejoras frente a comprar cada emulación por separado
Medición completa + cadena + espacialidad + escucha en un solo plugin en
español, con análisis automático, sin pagar módulos sueltos.

## Acabado visual v1
Panel gris cepillado, knobs metálicos con luz/sombra/escala y arco rojo,
interruptores metálicos, medidores grandes, tornillos de rack y logo EPMO
en esquina sin deformar, según las imágenes objetivo de equipo real.
Pendiente de refinar: VU analógicos entrada/salida dedicados, texturas
fotográficas y distribución fija tipo rack.

## v2 documentada
Presets por género, link estéreo ajustable en multibanda, calibración de
monitores por medición y **EPMO SYNTH** como instrumento hermano.

## Muestra de masterizado automática (ANALIZAR)
Reproduce la mezcla unos segundos y pulsa **ANALIZAR**: mide espectro por
bandas, RMS, pico y crest, y aplica ajustes iniciales de EQ, compresor de
bus, multibanda y drive del limitador hacia el objetivo elegido. Todo queda
editable después. Es análisis por medición, sin IA mágica.

## Compilar
JUCE se comparte desde `../epmo-vocal-chain/JUCE` (monorepo del paquete).
- Windows: doble clic en `build-windows.bat` (Visual Studio 2022 + CMake + Git).
- Linux: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j4`
  y test: `./build/EPMOMasterTest_artefacts/Release/EPMOMasterTest`

## Instalar el VST3 en Windows
Copia `EPMO MASTER.vst3` a `C:\Program Files\Common Files\VST3\` y re-escanea
los plugins en tu DAW.

## Limitaciones honestas de esta v1
- LUFS integrado sin gating BS.1770 completo (promedio de energía de toda la
  reproducción desde el último reset): muy cercano en música continua, puede
  diferir unas décimas en material con silencios largos.
- True Peak estimado por interpolación cúbica 4x, no sobremuestreo polifásico
  certificado: deja el techo a -1 dBTP para streaming como margen seguro.
- Limitador sin lookahead: transparente a drive moderado, puede distorsionar
  si se empuja muy fuerte.
- ESPACIAL 3D es amplitud/reflexiones estéreo, no audio inmersivo real.
- Sin presets de fábrica todavía (el estado del DAW sí se guarda).
- Formatos: VST3 + Standalone. Sin AU (Mac) ni AAX (Pro Tools) en esta v1.
