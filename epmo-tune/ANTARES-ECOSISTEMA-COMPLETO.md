# Ecosistema Antares Auto-Tune completo → EPMO TUNE PRO

**Fecha:** 14 de diciembre de 2026 · **Para:** Jorge Javier Ramos Bouvier / EPMO ENTERTAINMENT USA
**Orden:** analizar todo el ecosistema Antares (productos, pestañas, visualizaciones, definiciones y detalles técnicos de cada parámetro y botón) y aplicarlo a EPMO TUNE PRO con la misma calidad funcional del original.
**Fuentes:** solo públicas — manuales oficiales públicos, páginas de producto, prensa especializada y muestras/videos públicos, citados con URL al final.

## Límite legal y de diseño (no negociable)

- Se replican **funciones, parámetros, rangos, comportamiento audible y flujo de trabajo** públicos, con **motor y diseño propios EPMO** y la estética de la portada oficial de Jorge (panel cepillado gris/negro, rojo, plateado, ojo EPMO idéntico e integrado).
- **No** se copia código, interfaz exacta, marcas, nombres de presets, modelos de voz ni activos ajenos. Los nombres Antares aparecen solo en este documento interno de comparación; nunca en producto, página ni manual EPMO.
- Igualar el **comportamiento** sí; clonar la identidad no. Donde el original usa un nombre propietario (p. ej. su motor de vibrato), EPMO implementa la función equivalente con nombre propio.
- Ninguna cifra de latencia, precio o rendimiento se publica sin medición propia o fuente citada.

---

## 1. Mapa del ecosistema: 23 plugins en Unlimited

AutoTune Unlimited anuncia **23 plugins**: 3 ediciones de afinación + AutoKey, 5 herramientas IA de mezcla vocal y 14 efectos creativos, por **$35/mes o $210/año** [1][2]. Artist y Access fueron descontinuados en octubre de 2025 y sustituidos por la edición AutoTune (2026) [3]. Precios perpetuos públicos a diciembre de 2026: AutoTune $250, Advanced $450, Pro 11 $450 [2][4] (las ofertas del 50 % de fin de año no son el precio de lista [5]).

### 1.1 Afinación (4)

| Producto | Qué hace | Precio público | Equivalente EPMO (línea de 16) |
|---|---|---|---|
| **AutoTune Pro 11** | Buque insignia de estudio: Auto Mode en tiempo real + **Graph Mode** nota por nota (pitch y tiempo), **Harmony Player** de 4 voces, ARA2, Modern/Classic, MIDI completo | $450 perpetua [2][4] | **EPMO TUNE PRO** completo (Graph y Harmony completos en v2 declarada) |
| **AutoTune Advanced** | Buque insignia automático (sep 2026): motor Auto reconstruido, motor de vibrato que preserva/corta/refuerza, 3 modos de latencia (Live <1 ms), Formant Designer, teclado visual de 78 notas | $450 perpetua [6][7] | **EPMO TUNE PRO** modos Grabación/Mezcla HQ + vibrato natural/creado + formante |
| **AutoTune (2026)** | Edición sencilla y rápida: corrección automática, Flex-Tune, visualizador, control MIDI, compatible AutoKey 2 | $250 perpetua [2][8] | **EPMO TUNE PRO vista macro** + presets por género |
| **AutoKey 2** | Detecta tonalidad, escala, tempo (60–240 BPM, /2 y ×2) y referencia de afinación; modos Listen/File/Manual; envía Key/Scale a todas las instancias compatibles; automatización de cambios de tonalidad | ~$30 suelto; incluido en Unlimited [9][10] | **Auto Key integrado en TUNE PRO** + sincronía entre instancias y con **EPMO CONSOLE** |

Nota: existe además **Auto-Tune Hybrid** para DSP de Pro Tools/Avid (Carbon, HDX, VENUE), fuera del conteo de consumo [11]; en EPMO ese papel lo cubre el modo Grabación de baja latencia en nativo.

### 1.2 Cadena vocal IA (5) — $100 cada una de lista [12]

| Producto | Qué hace (parámetros públicos) | Equivalente EPMO |
|---|---|---|
| **Vocal Prep** | Limpieza IA de un clic (app standalone): quita zumbido, buzz, hiss y resonancia de cuarto conservando el tono | **EPMO CLEAN** + limpieza previa en TUNE PRO/VOCAL |
| **Vocal EQ** | EQ vocal de 6 bandas paramétricas, HP/LP, banda Air, Tilt, analizador de espectro, seguimiento de pitch | **EPMO EQ + ANALYZER** |
| **Vocal Compressor** | Compresor de **2 etapas** combinables (FET, Opto A, Opto B, Modern), sugerencia IA, saturación Warm, filtro de pitch en sidechain | **EPMO COMP** en dos etapas dentro de **VOCAL** |
| **Vocal De-Esser** | De-esser IA entrenado en voz; controles separados sibilantes suaves (S, Sh, Z) y duros (T, Ch, K); tiempo real | Módulo **De-esser en EPMO VOCAL** |
| **Vocal Reverb** | Reverb vocal IA: Hall/Plate/Room, Auto-EQ que sigue el pitch, 5 pre-efectos, 5 post-efectos, delay mono/ping-pong | **EPMO REVERB + ECHO** |

### 1.3 Efectos creativos (14)

| Producto | Qué hace | Precio público | Equivalente EPMO |
|---|---|---|---|
| **Metamorph** | Transformación vocal IA con modelos de voz entrenados éticamente, en tiempo real | $150 lista (ofertas ~$50) [5][13] | Módulo **Personaje** (formante/garganta); modelos de voz solo con licencias/consentimiento propios |
| **AutoTune EFX+ 10** | Afinación + rack multiefectos modular (13 efectos en 4 módulos reordenables) + generador de patrones melódicos Auto-Motion; 100+ patches | $230 lista [14] | **EPMO VOCAL + EPMOTRONIC + STUTTER/RISER** |
| **Harmony Engine** | 4 voces de armonía independientes, 7 modos de control, modelado de garganta, coro 2/4/8/16 por voz, humanización | $249–250 lista [15][16] | **Harmony de TUNE PRO** (v1 básica, v2 completa) |
| **Vocodist** | Vocoder con modelos clásicos (20), sintetizador de 8 voces y doble oscilador, control por voz o MIDI | $179 lista [14] | Módulo **Vocoder en EPMOTRONIC** (v2) |
| **Choir** | Multiplicador vocal: 1 voz → 4/8/16/32 voces al unísono con variación de pitch, tiempo y vibrato | ~$80 lista (oferta $40) [5] | **Coro EPMO en TUNE PRO** 2/4/8 (v1) |
| **Articulator** | Talkbox digital: transfiere articulación/formantes de la voz a otra señal o ruido | Solo Unlimited (AVOX Vault) [17] | Módulo **Talkbox en EPMOTRONIC** (v2) |
| **Aspire** | Controla la respirosidad/aspiración sin tocar el contenido armónico | Solo Unlimited [17] | Módulo **Aire/Respiración en VOCAL** |
| **Duo** | Doblador vocal automático realista con variación de pitch/tiempo/vibrato | Solo Unlimited [17] | **Doubler en TUNE PRO/VOCAL** |
| **Mic Mod** | Modelado de micrófonos: 100+ modelos clásicos/modernos sobre tu micro | Solo Unlimited [17] | **EPMO MIC** (38 perfiles genéricos propios, sin marcas) |
| **Mutator** | Diseñador extremo de voz: re-pitch en tiempo real + modelado de garganta, 24 efectos | Solo Unlimited [17][18] | **Personaje extremo en TUNE PRO** |
| **Punch** | Impacto vocal: compresión + ganancia + limitación con protección de sobrecarga | Solo Unlimited [17] | Módulo **Impacto en COMP/VOCAL** |
| **Slice** | Sampler vocal híbrido: trocea por transitorios y toca la voz como instrumento afinado; 200+ muestras | $179,99 lista [14] | **EPMO STUTTER + RISER**; sampler MIDI en EPMOTRONIC (v2) |
| **Throat** | Diseñador físico: modelo ajustable del tracto vocal | Solo Unlimited [17] | **Formant + Throat en TUNE PRO** |
| **Warm** | Saturación de tubo vintage, muy eficiente en CPU | Solo Unlimited [17] | **EPMO PREAMP** + excitador en MASTER |

**Lectura EPMO:** los 16 plugins EPMO cubren los 23 de Antares sin necesitar 23 productos: TUNE PRO absorbe afinación, AutoKey, armonías, coro, doblaje, garganta y personaje; VOCAL absorbe racks, de-esser, aire e impacto; CLEAN/EQ/COMP/REVERB/ECHO/MIC/PREAMP cubren la cadena IA y AVOX; EPMOTRONIC cubre vocoder/talkbox/patrones; STUTTER/RISER cubren Slice; CONSOLE integra todo por canal; MASTER/TOTAL no tienen equivalente directo en Antares (ventaja EPMO).

---

## 2. Pestañas, vistas y visualizaciones de Auto-Tune Pro

### 2.1 Barra global (siempre visible)
Preset (nombre, flechas, favorito, aleatorio, gestión), deshacer/rehacer, ajustes, bypass general, Tracking, Input Type + Learn, Key, Scale, Auto-Key, interruptor Auto/Graph, Modern/Classic, Harmony Player on/off, Formant on/off. En la portada EPMO de Jorge esta barra es: ojo + 1-Lead Vocals, título, Tracking, Input Type Alto/Tenor + Learn, Key, Scale Major + Auto Key, preset *Transparent, Auto/Graph Mode, Modern/Classic con punto rojo, Harmony Player, Formant, Transpose, Detune 440.0 Hz, Mix [19][20].

### 2.2 Auto Mode (vista principal)
Corrección automática en tiempo real hacia la nota de escala más cercana, con opción de baja latencia [20][21]. Visualizaciones:
- **Medidor central de nota y cents:** letra de la nota de salida en grande y arco de −100 a +100 cents que marca **cuánto se está corrigiendo** (si la entrada va +50 aguda, marca −50). Se lee de un vistazo cantando.
- **Teclado en vivo:** nota detectada resaltada en tiempo real sobre el teclado; estado por nota (escala/bypass/remove).
- **Perillas grandes:** Retune Speed y Humanize arriba; Flex-Tune y Natural Vibrato abajo (distribución de la portada EPMO).
- **Hold (copo):** congela la lectura del medidor y la nota del teclado mientras se mantiene pulsado; es ayuda visual, no congela audio.

### 2.3 Graph Mode (solo Pro)
Editor gráfico nota por nota de pitch y tiempo [21][22]:
- **Main Graph:** eje X = tiempo, eje Y = pitch (notas). Dentro se dibujan tres tipos de objeto de corrección: **Notes** (una nota destino constante por objeto), **Curves** (contorno continuo libre) y **Lines** (segmentos rectos).
- **Contorno de pitch detectado:** la curva real de la voz antes de corregir, para ver desviaciones, vibrato y deslizamientos.
- **Waveform Graph:** forma de onda alineada bajo el gráfico para ubicar frases, consonantes y respiraciones.
- **Herramientas:** Zoom, Hand (desplazar), Line, Curve, Note, Arrow (mover/seleccionar/editar), Split (cortar objetos), Range/Multi, y corrección de tiempo con Point Tool y Region Tool (mover audio sin destruir el original).
- **Generación automática:** Track Pitch o Pitch & Time (grabar el análisis), Create Curves/Notes desde audio, desde Auto Mode o desde MIDI; densidad de objetos ajustable.
- **Controles por objeto:** cada objeto o grupo con su Retune Speed, vibrato y formante propios.
- **ARA2:** en Logic, Studio One, Cubase y Nuendo el audio entra directo al editor sin renderizar en tiempo real; regla de tiempo sincronizada, bucles y re-track [21][22].
- Classic desactiva la edición de tiempo en Graph Mode [22].

### 2.4 Harmony Player (solo Pro, dentro de Auto Mode)
Hasta **4 voces de armonía** generadas en tiempo real desde la voz corregida, disparables en vivo o por MIDI [20][23]:
- Vista central con 4 botones grandes de disparo (Trigger) o vista Mixer con controles detallados por voz.
- Por voz: intervalo (fijo o de escala), formante, nivel, ancho/pan, solo.
- Global: Naturalize, Transition Time, Pitch Variation, Timing Variation, envolvente (Attack/Release), EQ (HP/BP/LP, frecuencia, pendiente, nivel), gate y ancho estéreo.
- Trigger individual o Trigger All; Latch (queda activo) o Momentary (mientras se mantiene); solo funciona con escala cromática, mayor o menor [23].

### 2.5 Advanced (panel desplegable)
Muestra/oculta los controles avanzados sin tapar lo principal; lo oculto sigue activo:
- **Create Vibrato:** forma (seno, sierra, cuadrada; Advanced añade triángulo), Rate (Hz), Onset Delay, Onset Rate, Variation, Pitch/Amplitude/Formant Amount [6][19].
- **Edit Scale Display:** una octava editable que aplica a todas: Bypass/Remove por nota, Set Major/Set Minor, Set All, Bypass All, Remove All, display de cents [11][24].
- **MIDI:** Target Notes, Learn Scale, All Octaves, asignación de CC a parámetros (Smart MIDI Learn) [24][25].

### 2.6 Teclado y escala
- Teclado de 6,5 octavas en Pro (78 notas en Advanced; C2–C6 en la portada EPMO) [6][24].
- **Bypass (naranja):** esa nota pasa sin corrección. **Remove (gris):** esa nota deja de ser destino y se corrige a la siguiente de escala. Así se crean escalas personalizadas [24][25].
- **Latch:** el clic cambia el estado y se queda. **Momentary:** solo mientras se mantiene pulsado, para «tocar» la melodía [11].
- Escalas: cromática, mayor, menor natural/armónica/melódica, modos (dórico, frigio, lidio, mixolidio, locrio), pentatónicas, blues, tonos enteros, disminuida, árabes/legacy y personalizada [19].

### 2.7 Visualizaciones que EPMO debe igualar en función
| Visualización | Qué muestra | Cómo se lee | Equivalente EPMO |
|---|---|---|---|
| Nota + arco de cents | Nota de salida y corrección aplicada −100…+100 | Centro = afinado; arco rojo = cuánto empuja el motor | Medidor central de la portada, fiel en tiempo real |
| Teclado en vivo | Detectada, raíz, destino, fuera de escala, bypass/remove | Un vistazo dice si Key/Scale están bien | Teclado C2–C6 pintado siempre, barra «Key/Scale/Notas» |
| Contorno de pitch (Graph) | Curva real vs objetos destino | Desviación visible frase a frase | Graph EPMO v2 (curva + notas) |
| Forma de onda | Audio alineado al gráfico | Ubica consonantes y ataques | Waveform bajo el Graph EPMO |
| Visualizador de vibrato (Advanced) | Forma del vibrato mientras se canta | Si el vibrato se preserva, corta o refuerza | Indicador de vibrato en Advanced EPMO |
| Teclado AutoKey | Notas detectadas encendidas | Notas agrupadas = detección clara; dispersas = dudar | Confianza de Auto Key visible en TUNE PRO |

---

## 3. Cada parámetro y botón: definición, rango y comportamiento

| Control | Definición técnica | Rango / defecto público | Comportamiento audible y uso típico |
|---|---|---|---|
| **Tracking** | Tolerancia de variación para seguir considerando la señal periódica (voz) | 0–100, defecto 50 [19] | Subir con voz aireada/ruidosa; bajar si hay clics o saltos de octava. Receta urbana pública: 40 [19] |
| **Input Type** | Algoritmo optimizado por registro esperado | Soprano, Alto/Tenor, Low Male, Instrument, Bass Instrument | Cambia ventana/rango de detección; graves = periodo largo. Elegir mal = errores de octava |
| **Learn** | Escucha la voz y deduce el registro | Botón de aprendizaje | Cantar unos segundos y selecciona el tipo correcto |
| **Key** | Nota raíz de la tonalidad | 12 notas | Con Scale define destinos; repinta teclado al instante |
| **Scale** | Tipo de escala (ver 2.6) | Lista + personalizada | Mayor↔menor cambia destinos en vivo, incluso a mitad de nota |
| **Auto Key** | Detecta tonalidad/escala (y tempo en AutoKey 2) y las aplica | Botón; Listen/File/Manual en AutoKey 2 [9] | Analizar el beat, no la voz sola; el productor confirma |
| **Retune Speed** | Constante de tiempo para llevar el pitch detectado a la nota destino | ms; 0 = instantáneo; guías 0–80+ [19] | 0–5 duro, 10–20 urbano, 25–50 natural, 50–80 ligero |
| **Amount** (Strength en otros) | Fracción de la corrección total que se aplica | 0–100 % | 50 % corrige la mitad del error; independiente de la velocidad |
| **Flex-Tune** | Zona de corrección alrededor de la nota: más Flex = zona menor, más gesto pasa | 0–100; solo Modern | Scoops y caídas expresivas no se «pegan»; cerca del centro sí corrige |
| **Humanize** | Retune más lento solo en la parte sostenida de notas largas | 0–100 | Notas cortas afinadas sin que las largas suenen congeladas |
| **Natural Vibrato** | Amplifica o reduce el vibrato presente (Preserve/Cut/Boost en Advanced) | Bipolar; 0 = intacto [6] | Reducir aplana sin invertir; reforzar exagera sin nota nueva |
| **Create Vibrato** | Genera vibrato donde no existe | Forma, Rate Hz, Onset Delay/Rate, Variation, Pitch/Amplitude/Formant Amount [19] | Vibrato 5–7 Hz que entra tras el ataque |
| **Formant** | Preserva/desplaza las resonancias del tracto vocal | On/off + perilla; ±12 semitonos en Advanced [6][7] | Sin «ardilla» al corregir; desplazar oscurece/aclara sin desafinar |
| **Throat Length** | Longitud modelada de la garganta en la corrección de formantes | Solo con Formant activo | Largo = oscuro/pecho; corto = brillante/fino |
| **Transpose** | Desplaza todo el pitch además de corregir | ±12 semitonos; Conform to Scale opcional | Transpone respetando la escala si Conform está activo |
| **Detune** | Referencia de afinación desde A=440 | −100…+100 cents (432 Hz = −31,8; 444 = +15,7) | Calibración exacta, no efecto |
| **Mix** | Mezcla seco/procesado | 0–100 % | Doble natural al bajar; sin salto de nivel |
| **Modern** | Algoritmo actual: limpio y natural incluso en extremos; Flex/Formant activos | Carácter por defecto | Corrección transparente con humanidad |
| **Classic** | Algoritmo clásico tipo Auto-Tune 5: más brillante, ataque y transiciones pronunciadas a retune rápido | Desactiva Formant, Throat, Transpose, Flex-Tune y edición de tiempo [19][22] | El escalón duro histórico; debe sonar distinto medible |
| **Low Latency / Live / HQ** | Modos de latencia (Advanced): Live <1 ms, Low Latency estudio, High Quality mezcla | Live 0,84 ms a 44,1 kHz; Low Latency Modern 112 muestras (2,3 ms a 48 kHz), Classic 37 (0,77 ms) [7] | Grabar con Live, mezclar con HQ; Classic solo Low Latency |
| **Hold** | Congela lectura del medidor y nota del teclado | Momentáneo | Ayuda visual de lectura |
| **Bypass/Remove/Latch/Momentary** | Estado por nota del teclado (ver 2.6) | Por tecla y por octava (Edit Scale) | Escalas personalizadas y melodía tocable |
| **MIDI Target Notes** | Las notas MIDI entrantes fijan el destino en tiempo real; sin notas MIDI, pasa sin afinar | Con All Octaves opcional [24][25] | Tocar la melodía con teclado/controlador |
| **MIDI Learn Scale** | Borra la escala y la reconstruye con las notas MIDI tocadas | Con All Octaves opcional [24] | Definir escala tocando acorde/melodía |
| **MIDI CC / Smart Learn** | Asigna controladores físicos a parámetros | Retune, Flex, vibrato y más [24] | Control en vivo en escenario/estudio |
| **Harmony Player** | 4 armonías disparables (ver 2.4) | Intervalo, formante, nivel, ancho, naturalize, transición, envolvente, EQ, gate | Armonías afinadas a la escala en vivo |
| **Presets** | Conjuntos completos por categoría/artista; asterisco = modificado | Flechas, favorito, aleatorio | Punto de partida por género, nunca jaula |
| **Undo/Redo, Settings, Multi-View** | Historial, preferencias (MIDI, atajos) y cambio entre instancias | — | Flujo de sesión profesional |

**Valores típicos por género** (consenso de guías y muestras públicas [19]): duro/trap Retune 0–5, Flex 0, Humanize 0 · urbano 5–20/0–30/0–20 · reguetón 5–15 · pop/R&B 10–25/10–40/10–50 · natural 25–50/20–60/20–60 · balada 50–100/40+/30–70 · coros 15–25.

---

## 4. Motor: lo que se sabe públicamente y qué hay que igualar

- **Detección:** el original sigue el pitch de forma continua y corrige hacia la nota destino de Key/Scale (Auto) o de los objetos dibujados (Graph) [21]. La literatura pública del campo (YIN/pYIN con histéresis anti-octava, ventana según registro) es el estándar que EPMO ya usa [19]. Tracking = umbral de periodicidad; Input Type = ventana/rango por registro.
- **Corrección:** desplazamiento con formantes preservados (familia PSOLA/modelado de tracto vocal). El empaste audible viene de granos coherentes en fase, nivel constante sin bombeo, consonantes protegidas y difusión corta controlable [19].
- **Vibrato:** Advanced detecta el vibrato intencional y lo protege incluso a retune máximo; Preserve/Cut/Boost y Narrow/Wide, con visualizador en tiempo real [6][7]. EPMO iguala la función: vibrato sobre el centro lento, nunca invertido, medido en cents pico a pico.
- **Latencias públicas:** Advanced Live **0,84 ms** a 44,1 kHz y <1 ms hasta 192 kHz (37 muestras); Low Latency Modern 112 muestras (2,3 ms a 48 kHz), Classic 37 (0,77 ms); núcleo estándar declarado 2,5 ms [7][19]. Son latencias **del plugin**, sin buffer ni interfaz. EPMO declara las suyas medidas por modo (Recording/Mix HQ) y las reporta al DAW; nunca cifras sin contar la detección.
- **Formantes:** preservación al corregir y desplazamiento ±12 semitonos con enlace Transpose/Formant en Advanced [6][7]. EPMO: formante por re-muestreo de grano, neutro exacto en 100.
- **Comportamiento a igualar (audible):** escalón duro a Retune 0–5 sin metal; natural a 25–50 sin congelar notas largas; consonantes intactas; sin warble al perder detección; nivel constante ±0,2 dB al cambiar de nota; silencio exacto en cero; mayor/menor y Key con efecto inmediato visible y audible.

## 5. Equivalencia funcional EPMO TUNE PRO: función → implementación propia → verificación

| Función Antares | Implementación EPMO propia | Verificación con medición |
|---|---|---|
| Tracking 0–100 | Umbral de periodicidad YIN ajustable | Señal ruidosa/aireada: detección estable sin saltos de octava a Tracking alto; clics al bajar |
| Input Type + Learn | Ventana/rango por registro + aprendizaje de rango | Graves A2 y agudos A5 sin error de octava; Learn elige el registro correcto |
| Key + Scale | Destinos por escala con teclado pintado y barra de notas | Mayor vs menor, misma entrada: destinos distintos; cambio en vivo a mitad de nota |
| Auto Key | Detección asistida con confianza visible; decide el productor | Beat conocido: propone Key/Scale correctos; duda visible si no hay claridad |
| Retune Speed ms | Constante exponencial en cents | Vibrato ±50 cents a 5,5 Hz: residual duro a 0 ms, natural a 50 ms |
| Amount % | Fracción independiente de corrección | Entrada +100 cents, Amount 50 % → salida +50 ±2 cents |
| Flex-Tune | Zona muerta suave alrededor de la nota | Scoop expresivo pasa; centro corrige; solo Modern |
| Humanize | Retune lento en sostenidas | Nota larga no congelada; notas cortas afinadas |
| Natural Vibrato | Escala sobre centro lento (Preserve/Cut/Boost EPMO) | Residual pp medido en tres posiciones sin invertir fase |
| Create Vibrato | Generador forma/rate/onset/variation | 5–7 Hz tras el ataque, profundidad en cents medida |
| Formant + Throat | Re-muestreo de grano + longitud de garganta | Timbre cambia sin desafinar; neutro exacto en 100 |
| Transpose ±12 + Conform | Desplazamiento en semitonos con respeto de escala | Salida en la nota esperada dentro/fuera de escala |
| Detune cents/Hz | Referencia 432–444 exacta | Salida 0,0 cents de error en cada referencia |
| Mix | Mezcla seco/procesado nivelada | Sin salto de nivel al barrer 0–100 % |
| Modern/Classic | Dos caracteres medibles; Classic atenúa lo que no aplica con explicación | Misma entrada: transición, vibrato residual y brillo distintos con números |
| Live/Low Latency/HQ | Recording / Mix HQ con latencia medida y reportada | Medida = reportada en muestras; alineación detector/audio verificada |
| Hold | Congela medidor y teclado | Lectura fija mientras se mantiene; audio intacto |
| Bypass/Remove/Latch/Momentary | Estado por nota persistente | Nota bypass pasa sin corregir; remove redirige a la siguiente de escala |
| MIDI Target/Learn Scale/CC | Destino por MIDI, escala desde MIDI, CC asignables | Melodía MIDI manda; sin notas pasa seco; CC mueve el parámetro |
| Harmony Player 4 voces | Armonías EPMO por intervalo/escala/MIDI con naturalize y envolvente | Intervalos exactos en cents, nivel/ancho por voz, disparo latch/momentary |
| Graph Mode + ARA2 | Editor EPMO de curva/notas/tiempo (v2 declarada) | Objetos editan pitch/tiempo sin destruir; nada fingido en v1 |
| Presets por género | Presets EPMO originales con valores de la tabla por género | Cargar actualiza todo el estado visual; editar marca asterisco |
| Medidor nota/cents | Nota de salida + corrección −100…+100 fiel | Entrada +50 aguda marca −50; nota correcta en todo el rango |
| Empaste (extra EPMO) | Difusión corta allpass + cruce estéreo controlable | Silencio exacto en cero; cola medida al cortar |

## 6. Conclusión para Jorge

El ecosistema Antares reparte en 23 plugins y suscripción lo que EPMO cubre con 16 de pago único. EPMO TUNE PRO iguala función por función al original — Auto, Graph (v2), Harmony, MIDI, teclado, formantes, vibrato y latencias declaradas — con motor propio, la estética de tu portada y el logotipo EPMO idéntico. La diferencia EPMO: A/B honesto, parámetros personalizables sin jaula de preset, empaste controlable y ninguna cifra inventada. Sin precio ni tienda hasta tu prueba en Cubase y las opiniones de productores amigos.

## Fuentes

1. Antares, contenido de AutoTune Unlimited (23 plugins): https://www.antarestech.com/promotions/ace-studio
2. Antares, precios perpetuos y suscripción: https://www.antarestech.com/blog/your-first-plugin-purchase-a-complete-beginners-guide
3. NoteVibes, línea Antares 2026 (Artist/Access descontinuados): https://notevibes.com/blog/best-autotune-software
4. Aeolists, precios verificados dic 2026: https://www.aeolists.com/blog/best-autotune-software/
5. MusicManta, ofertas fin de año 2026 (no precio de lista): https://www.musicmanta.com/black-friday-plugin-deals/antares-autotune-black-friday
6. Antares oficial, presentación AutoTune Advanced: https://www.antarestech.com/blog/introducing-autotune-advanced
7. Antares Support, FAQ Advanced (latencias por modo): https://help.antarestech.com/hc/en-us/articles/53453475818004-AutoTune-Advanced-FAQ
8. Sweetwater, catálogo Antares (AutoTune 2026): https://www.sweetwater.com/brand/antares/software-plugins
9. ToneAudio, AutoKey 2 (modos, 60–240 BPM, sincronía): https://toneaudio.io/product/antares-autokey-2/
10. VST3s, AutoKey 2 precio y función: https://www.vst3s.com/plugins/antares-autokey-2/
11. Antares, manual público Auto-Tune Hybrid (teclado, Latch/Momentary, MIDI): https://antares-web-frontend.sfo3.cdn.digitaloceanspaces.com/documentation/pdfs/Auto-Tune-Hybrid-Manual.pdf
12. Antares, tabla cadena vocal IA y precios: https://antarestech.com/blog/14-best-vocal-processing-and-audio-effects-techniques
13. Antares, venta Metamorph y efectos creativos: https://www.antarestech.com/blog/spring-into-summer-sale-2026
14. Adorama, fichas EFX+ 10 / Slice / Vocodist con precios: https://www.adorama.com/antares-auto-tune-efx-10-plugin-perpetual-license-download/p/ant21005el
15. KVR, Harmony Engine ficha y precio: https://www.kvraudio.com/product/harmony-engine-by-antares-audio-technologies
16. ToneAudio, Harmony Engine (4 voces, 7 modos, coro): https://toneaudio.io/product/antares-harmony-engine/
17. Adorama, Unlimited/AVOX Vault (Articulator, Aspire, Duo, Mic Mod, Mutator, Punch, Throat, Warm): https://www.adorama.com/antares-auto-tune-unlimited-vocal-effects-software-1-year-subscription/p/ant30013
18. Gear4Music, AVOX 4 (Mutator 24 efectos, Choir 32, Mic Mod 100+): https://www.gear4music.com/us/en/Recording-and-Computers/Antares-AVOX-4--Vocal-Toolkit/436Q
19. Investigación EPMO previa con 34 fuentes (botón por botón, física, géneros): ~/workspace/epmo-tune/INVESTIGACION-AUTOTUNE-DEFINITIVO.md
20. Sound On Sound, reseña Auto-Tune Pro 11 (Harmony Player, Graph): https://www.soundonsound.com/reviews/antares-auto-tune-pro-11?amp
21. Manual público Auto-Tune Pro 11 (índice y Graph Mode): https://www.manualslib.com/manual/4641569/Antares-Auto-Tune-Pro-11.html
22. ToneAudio, Pro 11 (Graph, ARA2, objetos, tiempo): https://toneaudio.io/product/antares-auto-tune-pro-11/
23. ProducerSources, Pro 11 Harmony Player y MIDI: https://producersources.com/product/antares-auto-tune-pro-x/
24. Computer Music vía Thomann, Pro (Edit Scale, Target Notes, Learn Scale, CC): https://www.thomann.co.uk/prod_pdfreview_60739-cmu258rev_autotunepro.pdf
25. UAD, manual Auto-Tune Realtime Advanced (MIDI, Bypass/Remove): https://media.uaudio.com/support/manuals/dd/Auto-Tune%20Realtime%20Advanced%20Manual.pdf
26. DAWPlugins, línea Antares y cadena IA detallada: https://dawplugins.net/deals/plugin-deal/antares-sale/
27. B&H, AVOX 4 (11 herramientas, Choir 32, Mic Mod): https://www.bhphotovideo.com/c/product/1311725-REG/antares_audio_technologies_35004e_avox_4_antares_vocal.html
