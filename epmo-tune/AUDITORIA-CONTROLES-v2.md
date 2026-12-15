# EPMO TUNE PRO v2 — Auditoría botón por botón

Cada control visible ejecuta su función real. Verificación: test DSP offline
(`Tests/DspTest.cpp`, salida en RESULTADOS-TESTS-v2.txt) + capturas de la
interfaz compilada en cada estado (`ui-*.png`).

| Control | Parámetro | Efecto real medido/visible |
|---|---|---|
| Tracking | tracking | Umbral YIN 0.10–0.25 + puerta RMS: sensibilidad de detección |
| Input Type | inputType | Rango de detección (Soprano 220–1200 … Bass 30–400 Hz); graves 82/55 Hz detectados en test |
| Learn | — | Elige Input Type desde el rango cantado (media de Hz detectados) |
| Key | key | Tonalidad: caja visible clicable, teclado repinta al instante, raíz marcada, info en barra inferior |
| Scale | scale | Mayor/Menor/etc: notas fuera atenuadas en teclado; cuantización sigue la escala en cada hop (test mayor/menor + cambio en vivo) |
| Auto Key | — | Propone Key/Scale desde el histograma de notas cantadas |
| Preset < > y lista | preset | Aplica retune/flex/humanize/vibrato/amount/character/empaste; nombre visible actualizado |
| Auto Mode / Graph Mode | mode | Graph muestra curva de desviación en vivo (edición por nota: v2, rotulado) |
| Modern / Classic | character | Classic: sin Flex/Humanize, retune ×0.7 más agresivo (test: Classic ignora Flex) |
| Harmony Player | harmonyOn | Voz PSOLA extra al intervalo (test: RMS sube) |
| Formant | formant | Re-muestreo de grano ±6 st (test: centroide cambia 388→784) |
| Transpose | transpose | ±12 st (test: +12 = +1200 cents) |
| Detune | detune | Referencia 432–444 verificada exacta |
| Mix | mix | Seco retrasado alineado, sin peine (test Mix 0 = seco) |
| Retune Speed | retuneSpeed | Constante exponencial ms (test vibrato/escalones) |
| Flex Tune | flexTune | Zona muerta suave (test: reduce corrección cerca) |
| Natural Vibrato | naturalVibrato | +100 preserva (94 cents pp), −100 aplana (5.3) |
| Humanize | humanize | Retune más lento en notas largas |
| Amount (Advanced) | amount | Test 50% = mitad exacta |
| Throat (Advanced) | throat | Shelf grave del tracto (test centroide/nivel) |
| Empaste (Advanced) | empaste | Difusión allpass controlable; silencio exacto a 100 |
| Harmony Int/Mix, Doubler/Amt | harmony* doubler* | Intervalo y nivel de la voz extra; doubler +7 cents |
| A / B (Advanced) | — | Guarda/compara dos configuraciones completas incl. teclado |
| Latency Mode | latencyMode | Recording 12 ms / Mix HQ 24 ms, se aplica al instante |
| Bypass | bypass | Passthrough exacto |
| Remove/Exempt | keyboardEdit | Modo de clic en teclado, etiqueta dinámica |
| Latch | latch | Fija el estado de la tecla o momentáneo al pulsar |
| Teclado C2–C6 | noteState | Remove/Bypass por nota en todas las octavas (tests) |
| Medidor (clic) | — | Hold congela nota/desviación |
| Advanced | — | Expande la ventana; panel sin solapar perillas/medidor/teclado |

Solapes corregidos: barra inferior (sin línea/puntos sobre botones, info de
escala centrada), panel Advanced en franja expandida, Graph sobre el medidor
sin tapar controles, Key/Scale en cajas visibles, tamaño inicial 1024×640.
