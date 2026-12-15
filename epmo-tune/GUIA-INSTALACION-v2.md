# EPMO TUNE PRO v2 — Guía breve de instalación y primera prueba (Cubase)

Corrector de afinación de **EPMO ENTERTAINMENT USA** (VST3 + Standalone,
Windows). Latencia del plugin: **Recording 12 ms / Mix HQ 24 ms**, a lo que
se suma el buffer de tu interfaz de audio.

## 1. Instalar

### Windows 64 bits (recomendado)
1. Descomprime el ZIP **una sola vez** (dentro no hay otro ZIP).
2. Ejecuta **`EPMO-TUNE-PRO-Setup-2.0.0.exe`** y acepta el permiso de
   administrador. Instala el VST3 en la carpeta común que lee Cubase
   (`C:\Program Files\Common Files\VST3\EPMO TUNE PRO.vst3`) y el programa
   independiente (Standalone) con acceso directo.
3. Si prefieres instalar a mano: copia la carpeta completa
   `EPMO TUNE PRO.vst3` a `C:\Program Files\Common Files\VST3\`
   (reemplaza la versión anterior si existía) y deja
   `EPMO TUNE PRO.exe` donde quieras para probar con micrófono.

### Windows 32 bits (solo para un DAW de 32 bits)
Copia la carpeta `EPMO TUNE PRO.vst3` del paquete de 32 bits a
`C:\Program Files (x86)\Common Files\VST3\`. No mezcles arquitecturas:
Cubase de 64 bits necesita el VST3 de 64 bits.

## 2. Que Cubase lo vea (escaneo VST3)
1. Abre Cubase → **Studio → VST Plug-in Manager**.
2. Pulsa el botón de **reescanear** (rescan) y espera a que termine.
3. Busca **EPMO TUNE PRO** en la lista. Si no aparece, revisa en el mismo
   gestor que la ruta `C:\Program Files\Common Files\VST3` esté incluida y
   que el plugin no haya quedado en la lista de bloqueados (blacklist);
   si está bloqueado, reactívalo y reescanea.
4. En la pista de audio de la voz: **Inserts → EPMO TUNE PRO**. Ponlo
   **primero en la cadena vocal**, sobre la voz seca y monofónica (sin
   reverb ni dobles antes).

## 3. Primera prueba: Key y Scale (lo más importante)
1. **Key**: pulsa la caja Key y escoge la tonalidad de la canción
   (C, C#, D…). **Scale**: Major o Minor según la canción.
2. El teclado de abajo muestra la escala al instante: notas fuera
   atenuadas, raíz con punto rojo, y la barra indica
   «Key: A  Scale: Major  Notas: …».
3. Si la tonalidad está mal, el autotune corrige a notas equivocadas:
   es la causa nº 1 de que «suene raro». Si no la sabes, canta unos
   segundos y pulsa **Auto Key**: muestra las tonalidades probables con
   su confianza; si la confianza es baja no cambia nada solo, decides tú.
4. **Input Type**: escoge tu registro (Soprano, Alto / Tenor, Low Male;
   Instrument / Bass Instrument para instrumentos).

## 4. Modern vs Classic
- **Modern**: transparente y musical. Flex, Humanize y Natural Vibrato
  activos; formante neutro. Para corrección natural (pop, R&B, salsa,
  balada).
- **Classic**: el autotune clásico marcado, con escalón. Retune corto
  aunque lo subas, vibrato aplanado, formante que sigue a la corrección.
  Flex/Humanize/Vibrato/Formant/Transpose se ven atenuados porque en
  Classic no aplican. Para el efecto de reguetón/trap.
- Cambiar en vivo no chasquea ni salta de nivel.

Valores al insertar: Modern, Retune 20, Flex 25, Humanize 30,
Tracking 50, Empaste 25, Formant 100, Detune 440.0 Hz, Mix 100%.
Orden de ajuste: Input Type → Key/Scale → Modern/Classic → Retune →
Flex → Humanize. Retune Speed: 0–5 ms efecto total · 10–20 ms moderno ·
40–80 ms transparente.

## 5. Advanced y Funciones +/−
Al abrir, la vista es sencilla. **Advanced** expande la ventana con el
detalle (Empaste, Coros, General…); dentro de Advanced, el botón
**Funciones +** despliega una franja extra y **Funciones −** la vuelve a
esconder. Nada de eso hace falta para la primera prueba.

En esa franja está el selector de ejecución **Voz / Instrumento / Oído**:
- **Voz**: afinación vocal completa (el modo normal).
- **Instrumento**: analiza y guía la afinación de un instrumento; el
  sonido no se toca.
- **Oído**: guía suave (corrección al 25%) para entrenar el oído sin
  que el plugin cante por ti.

En Advanced también están: **Empaste** (pega la voz; 25% por defecto,
0 = seco), **Coros y armonías** (Duo/Trio/Coro y Harmony Player que
sigue Key/Scale), **Detector IA** (Híbrido recomendado; todo corre
dentro del plugin, sin internet) y **Latency Mode**: grabando usa
**Recording** con buffer de interfaz bajo (64–128); mezclando, **Mix HQ**.

## 6. Si algo no suena como esperas
- Notas equivocadas → Key/Scale de la canción (o Auto Key tras cantar).
- No detecta graves/agudos → Input Type correcto y Tracking ~50.
- Retardo al cantar → buffer bajo + Recording; el total es plugin
  (12 ms) + buffer de la interfaz. Usa auriculares al monitorizar.
- Cubase no lo ve → repite el escaneo del paso 2 y comprueba que
  instalaste la arquitectura correcta (64/32).

## 7. Qué reportar si falla algo
Para poder reproducirlo, manda:
1. Versión de Cubase y de Windows, y si es 64 o 32 bits.
2. Sample rate del proyecto y tamaño de buffer de la interfaz.
3. Key/Scale, Modern/Classic, preset y modo Voz/Instrumento/Oído que
   estabas usando, con una captura de la ventana del plugin.
4. Qué esperabas y qué pasó, y en qué momento (al insertar, al cantar,
   al cambiar un control…).
5. Si el **Standalone** (`EPMO TUNE PRO.exe`) funciona o falla igual, y
   si Cubase dejó el plugin en la lista de bloqueados.
6. Si puedes, un fragmento corto de la voz seca sin procesar.

— Equipo de EPMO ENTERTAINMENT
