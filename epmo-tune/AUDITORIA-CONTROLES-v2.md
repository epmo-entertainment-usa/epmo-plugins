# EPMO TUNE PRO — Auditoría botón por botón (14 dic 2026, noche)

Motor y diseño propios EPMO, estética de la portada de Jorge. Funciones,
rangos y comportamiento equivalentes a los públicos de referencia; sin
copiar código, marcas, interfaz exacta ni presets ajenos.
Verificación: `Tests/DspTest.cpp` (51 comprobaciones, salida en
RESULTADOS-TESTS-v2.txt, TEST OK) + capturas `capturas-v2/ui-1..13.png`
miradas una a una contra la portada oficial.

## Modern vs Classic (corrección pedida por Jorge)

Antes: Classic solo hacía `retune*0.7` e ignoraba Flex/Humanize en
silencio; el cambio apenas se sentía y los controles parecían muertos.

Ahora, dos caracteres reales con mezcla suave de ~25 ms al cambiar en
vivo (sin chasquido: salto máximo de muestra 0,113; sin salto de nivel:
−7,88 dB Modern vs −7,69 dB Classic):

- **Modern**: transparente y musical. Flex, Humanize y Natural Vibrato
  activos, formante neutro salvo ajuste del usuario, Empaste del usuario.
- **Classic**: autotune clásico marcado. Retune comprimido a 0–12 ms con
  el escalón característico, cuantización dura de la desviación
  instantánea, histéresis de nota mínima, el formante sigue parcialmente
  a la corrección (35%) y suelo propio de Empaste. Como en el original,
  Flex/Humanize/Natural Vibrato/Formant/Transpose/Throat no aplican: se
  ven atenuados, desactivados, con tooltip y aviso en la barra inferior.

Medido, misma entrada (vibrato ±50 cents a 5,5 Hz, Retune 20, Flex 50,
Humanize 50, Vibrato +80): vibrato residual **98,3 cents pp Modern vs
7,9 Classic**. Transición con Retune 80 a 0,17 s: **445,5 Hz Modern vs
440,0 Classic** (meta 440). Centroide con corrección 466→440:
**754,5 Modern vs 746,9 Classic** (el formante clásico sigue). Silencio
Classic con Empaste 100: 0 exacto. Calibración Classic A4+60 cents:
error 0 cents.

## Tabla control → función → prueba → resultado

| Control | Función | Prueba | Resultado |
|---|---|---|---|
| 1-Lead Vocals (superior) | Categoría fija como la portada; el preset va en pantalla central | Captura ui-6/ui-8 | Fijo, no lo pisa el preset |
| Tracking 0–100 (def. 50) | Sensibilidad YIN | Test detección por registro | Actúa en umbral y puerta |
| Input Type + Learn | Rango Soprano/Alto-Tenor/Low Male/Instrument/Bass; Learn por media Hz | Graves 82/55 Hz detectados | OK |
| Key (12) | Tonalidad; teclado repinta, raíz punto rojo, barra de notas | Capturas ui-1/ui-2, test Mayor/Menor | F#4: 370 Hz Mayor, 349 Menor; cambio en vivo aplica |
| Scale (17, incl. Arabic) | Major/Minor/modos/pentatónicas/Blues/Custom/Arabic | Test escala + teclado atenuado | OK |
| Auto Key | Histograma → mejor Key/Scale Major/Minor | Código + guía (cantar ≥5 s) | Aplica; sin tempo ni sincronía entre instancias (pendiente) |
| Presets < > (9 EPMO) | Retune/Flex/Humanize/Vibrato/Amount/Character/Empaste por género | ui-8 Regueton Efecto Classic atenuado | OK |
| Auto / Graph Mode | Graph: curva de desviación en vivo | ui-4/ui-5 | Curva real; edición por nota aún no (rotulado «en camino») |
| Modern / Classic | Ver arriba | 7 tests nuevos | Diferencia medida clara |
| Harmony Player | 1 voz PSOLA al intervalo + Mix; Doubler +7 cents | Test RMS sube | OK; 4 voces/MIDI pendiente |
| Formant 0–200 (100 neutro) | Re-muestreo de grano ±6 st | Centroide 388→784 | OK; atenuado en Classic |
| Transpose ±12 st | Desplaza destino | +12 = +1200 cents | OK; atenuado en Classic |
| Detune 432–444 Hz | Referencia; muestra Hz + cents | 432/440/444 exactos, 0,0 cents | OK |
| Mix 0–100% | Seco retrasado alineado | Mix 0 = seco | OK |
| Retune Speed 0–400 ms (def. 20) | Constante exponencial | Vibrato/escalones | OK |
| Flex Tune (def. 25) | Zona muerta suave | Reduce corrección cerca | OK; atenuado en Classic |
| Natural Vibrato −100..100 | −100 aplana, +100 preserva | 5,3 vs 94 cents pp | OK; atenuado en Classic |
| Humanize (def. 30) | Retune lento en notas largas | Test vibrato Modern | OK; atenuado en Classic |
| Medidor central | Nota destino + cents de corrección −100..+100, Hz detectada, Hold/copo congela lectura | ui-6 (A, −54 cents, 227,0 Hz) | Fiel al audio |
| Advanced: Amount | Fuerza independiente | 50% = mitad exacta (+50,1 de +100) | OK |
| Advanced: Throat | Shelf del tracto | Centroide/nivel | OK; atenuado en Classic |
| Advanced: Empaste (def. 25) | Difusión allpass + cruce estéreo | Silencio exacto a 100, cola −57 dB | OK |
| Advanced: Latency Mode | Recording 12 ms / Mix HQ 24 ms, reportada = medida (576 muestras) | Test latencia | OK |
| Advanced: A/B | Guarda/recupera estado completo + notas | Código | OK |
| Bypass / Remove / Latch | Por nota en teclado C2–C6; persiste en estado | Remove A→B4 exacto; Bypass sin corregir | OK |
| Teclado C2–C6 | Escala visible, fuera atenuadas, raíz, detectada roja, destino naranja | ui-1..ui-10 | OK |

## Pendiente honesto (plan, sin fingir)

- Graph editable por nota + ARA2: hoy solo curva en vivo rotulada.
- Harmony 4 voces, MIDI Target/Learn Scale/CC, Create Vibrato completo.
- Auto Key con tempo, confianza visible y sincronía entre instancias;
  Groups y HeatMap (P1 de COMPETENCIA-Y-USUARIOS-AUTOTUNE.md).
- Latencia 12/24 ms frente a cifras <1–7 ms de la competencia: el motor
  EPMO cuenta la ventana de detección y alinea corrección con audio;
  prioriza calibración y feeling. Reducirla exige otro compromiso
  detección/latencia, decisión tras la prueba de Jorge en Cubase.
