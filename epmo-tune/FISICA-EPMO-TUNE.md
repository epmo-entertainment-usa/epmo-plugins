# EPMO TUNE PRO v2 — Física aplicada e investigación

Reconstrucción desde cero (14 dic 2026) tras la prueba de Jorge en Cubase:
«no afina bien, los tonos no funcionan como deben, no le da ese feeling de
autotune… una especie de delay/reverb que hace que suene más empastado…
la afinación no está equilibrada ni calibrada».

## Diagnóstico del motor v1 (medido en código)

1. **Desalineación detección/audio**: el detector miraba 2048 muestras
   (42 ms) y corregía el audio de *ahora*: la corrección llegaba ~21 ms
   tarde respecto a la muestra corregida. Cantando notas en movimiento,
   corregía la nota anterior.
2. **Shifter granular de 2 taps, ventana de 2 ciclos**, sin marcas de tono
   ni coherencia de fase: peine de fase, sonido metálico, formantes
   destruidos, nivel inestable.
3. **Salto a cero al perder detección** (consonantes/respiración): warble.
   Puerta de ruido que recortaba la voz suave.
4. **Latencia incompleta**: «2-3 ms» era solo el tap en régimen, sin contar
   la ventana de detección.
5. **Teclado sin escala visible**: cambiar Mayor↔Menor no se veía en las
   notas (bug reportado por Jorge) y Key era texto suelto difícil de pulsar.

## Física aplicada en v2 (motor propio, sin copiar código ni marcas)

| Parámetro / fenómeno | Valor aplicado | Por qué suena empastado/profesional |
|---|---|---|
| Detección YIN (de Cheveigné & Kawahara 2002) | Función de diferencia + CMNDF, primer valle < umbral 0.10–0.25 según Tracking, interpolación parabólica | El primer valle evita errores de octava; la parábola da precisión de cents. Graves con ventana larga (1024/2048), diezmado ×2 con FIR |
| Alineación | Audio retrasado latencia fija: Recording 12 ms, Mix HQ 24 ms | La corrección se aplica a la muestra analizada, no a la de 21 ms después |
| TD-PSOLA (Moulines & Charpentier) | Marcas por periodo en el pico glotal, granos Hann asimétricos ~1.5 periodos, re-espaciados a P/ratio, marcas fraccionarias con interpolación cúbica | El grano conserva la forma del tracto vocal → formantes preservados (no chipmunk); solape coherente en fase = el «empaste» |
| Nivel en dB | Normalización OLA + igualación RMS lenta clamp ±3 dB, TC 120 ms | Sin bombeo ni saltos de volumen al corregir o cambiar de nota |
| Retune Speed | Constante de tiempo exponencial en cents: 0–5 ms efecto duro, 10–20 musical, 40–80 transparente (rangos públicos de la industria) | La transición entre notas glida como la voz real; rápido = escalones urbanos, lento = invisible |
| Vibrato natural 5–6 Hz, ±25–60 cents típico | Corrección sobre el centro lento (TC 150 ms) con knob +100; knob −100 acorta la constante de retune | Preservar o aplanar el vibrato sin invertirlo (error medido y corregido) |
| Flex Tune | Zona muerta suave 0–50 cents, cuadrática | Tolera expresión cerca de la nota sin dejar de corregir lejos |
| Humanize | Retune hasta ×2.5 más lento en notas >150 ms | Notas largas con drift natural, cortas corregidas |
| Formante | Re-muestreo del grano PSOLA ±6 semitonos (100 = neutro exacto) | Mueve el color del tracto sin mover el tono, física real, no un EQ |
| Consonantes/sin voz | Seco retrasado con crossfade 6 ms, corrección se mantiene y decae en 120 ms | Sin buzz, sin cortes, sin warble |
| Empaste (nuevo, Advanced) | Difusión allpass 0.9–2.1 ms + cruce estéreo, mezcla máx ~0.22, defecto 25% | La cola de fase de pocos ms que el oído percibe como «delay/reverb» que pega la voz; controlable, cero ruido |
| Referencia | A440, Detune 432–444 Hz verificado | Calibración equilibrada en todo el rango |

## Medido offline (voz sintética con armónicos, 48 kHz)

- Calibración +60 cents de entrada → error de salida ≤0.1 cents de A2 a A5,
  nivel 0.00 dB de diferencia en todos los registros.
- Detune 432/440/444: salida exacta en la referencia (0.0 cents).
- Vibrato ±50 cents a 5.5 Hz: Retune 0 → 9.6 cents pp (duro);
  Retune 50 → 76 cents pp (natural); knob +100 → 94; knob −100 → 5.3.
- Mayor vs Menor, misma entrada F#4 en A: Mayor → 370.0 Hz (se queda),
  Menor → 349.2 Hz (F). Cambio de escala en vivo a mitad de nota: aplica.
- Amount 50% → +50.1 cents de +100. Remove A → B4 exacto. Bypass de nota
  → sin corregir. Glissando → escalones exactos de la escala.
- Silencio exacto 0.0 incluso con Empaste 100. Consonante (ruido) pasa sin
  cortarse y la voz vuelve afinada. Onset sin chasquido (salto máx 0.037).
- Latencia real medida = reportada: 576 muestras = 12.0 ms (Recording).
  Es más que los «2-3 ms» del v1 porque ahora sí cuenta la detección:
  un periodo de voz tenor son 5–9 ms y hay que escucharlo para afinarlo.
  En Cubase, la compensación de latencia alinea las demás pistas; al
  monitorear cantando se suma el buffer de la interfaz.

## Fuentes públicas

- YIN: de Cheveigné & Kawahara, JASA 2002. Resumen: https://dsp.gundy.dev/audio-coding/pitch-detection/
- TD-PSOLA y formantes: https://dsp.gundy.dev/audio-coding/pitch-shifting/
- Rangos de Retune Speed: https://www.antarestech.com/blog/tutorial-getting-started-with-autotune
- Vibrato 5–7 Hz, extensión típica: https://www.voicescience.org/lexicon/vibrato/
