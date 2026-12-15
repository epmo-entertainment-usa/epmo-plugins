# EPMO TUNE PRO v2 — Instalación y primera prueba (Cubase)

Motor reconstruido desde cero: detección YIN + PSOLA con formantes
preservados, calibración equilibrada en todo el rango y control de
Empaste. Latencia real: Recording 12 ms / Mix HQ 24 ms.

## Instalar (Windows 64 bits)
1. Descomprime el ZIP (una sola vez, no hay ZIP dentro de ZIP).
2. Copia la carpeta completa `EPMO TUNE PRO.vst3` a:
   `C:\Program Files\Common Files\VST3\`
   (si ya existía la versión anterior, reemplázala).
3. Abre Cubase → Studio → VST Plug-in Manager → reescanear.
4. Pista de audio de la voz → Inserts → busca **EPMO TUNE PRO**.

Windows 32 bits: carpeta `32bits\EPMO TUNE PRO.vst3` a
`C:\Program Files (x86)\Common Files\VST3\` (DAW de 32 bits).

## Modern vs Classic
- **Modern**: transparente y musical. Flex, Humanize y Natural Vibrato
  activos; formante neutro. Para corrección natural y pop/R&B/salsa.
- **Classic**: el autotune clásico marcado, con escalón. Retune corto
  aunque lo subas, vibrato aplanado, formante que sigue a la corrección.
  Flex/Humanize/Vibrato/Formant/Transpose se ven atenuados porque en
  Classic no aplican (como en el original). Para reguetón/trap efecto.
- El cambio en vivo no chasquea ni salta de nivel.

Valores al insertar: Modern, Retune 20, Flex 25, Humanize 30,
Tracking 50, Empaste 25, Formant 100, Detune 440.0 Hz, Mix 100%.
Flujo: primero en la cadena vocal → Input Type → Key/Scale →
Modern/Classic → Retune → Flex → Humanize. Voz seca y monofónica.

## Primera prueba (importante: la tonalidad)
1. **Key**: pulsa la caja Key y escoge la tonalidad de la canción
   (C, C#, D…). **Scale**: Major o Minor según la canción.
   El teclado de abajo muestra la escala al instante: notas fuera
   atenuadas, raíz con punto rojo, y la barra dice
   «Key: A  Scale: Major  Notas: …». Si la tonalidad está mal,
   el autotune corrige a notas equivocadas.
2. **Input Type**: Alto / Tenor para tu voz.
3. Presets para empezar:
   - *Regueton Efecto* / *Trap Marcado*: feeling urbano marcado.
   - *Regueton Natural*: corrección musical sin exagerar.
   - *Transparent*: natural, casi invisible.
4. Retune Speed: 0–5 ms efecto total · 10–20 ms moderno ·
   40–80 ms transparente.
5. **Empaste** (Advanced): 25% por defecto pega la voz; súbelo si
   quieres más «cola», bájalo a 0 si lo quieres seco.
6. Grabar monitorizándote: Advanced → Latency Mode **Recording (low)**
   y buffer de interfaz bajo (64–128). Mezclando: **Mix HQ**.

## Si algo no suena como esperas
- Notas equivocadas → Key/Scale de la canción (o pulsa **Auto Key**
  después de cantar unos segundos).
- No detecta graves/agudos → Input Type correcto y Tracking ~50.
- Retardo al cantar → buffer bajo + Recording; el total es
  plugin (12 ms) + buffer de la interfaz.
