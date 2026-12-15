# Investigación profunda: el autotune definitivo EPMO TUNE PRO

**Fecha:** 14 de diciembre de 2026 · **Para:** Jorge Javier Ramos Bouvier / EPMO ENTERTAINMENT USA
**Alcance:** documentación pública, manuales, artículos técnicos y muestras/videos públicos de autotunes profesionales, más la física de la corrección vocal. Solo fuentes públicas; sin software pirata ni credenciales.
**Regla EPMO:** motor, diseño, nombres de presets e interfaz propios. Se estudian funciones, rangos y valores públicos; no se copia código, marcas, interfaces ni presets ajenos.

---

## 1. Resumen ejecutivo: qué hace que un autotune suene «de verdad»

1. **La tonalidad manda.** Con Key/Scale equivocados, ningún ajuste salva la toma: el motor corrige hacia notas que no son de la canción. Todas las guías serias ponen Key/Scale e Input Type antes que Retune Speed.
2. **Retune Speed es el carácter.** 0–5 ms = efecto duro escalonado; 10–20 ms = urbano moderno ajustado; 25–50 ms = corrección natural; 50–80 ms = toque ligero que conserva vibrato y deslizamientos.
3. **Flex-Tune y Humanize son la humanidad.** Flex deja pasar los gestos expresivos lejos de la nota y solo corrige cerca del centro; Humanize afloja la corrección en notas largas para que no suenen congeladas.
4. **Modern vs Classic no es un adorno.** En el original, Classic revive el algoritmo antiguo: más brillante, ataque y transiciones más pronunciadas a retune rápido, y desactiva Formant, Throat, Transpose y Flex-Tune. Si en EPMO el cambio no se escucha, está mal ejecutado.
5. **El empaste es física, no magia.** Viene de granos PSOLA coherentes en fase con formantes preservados, nivel constante sin bombeo, consonantes protegidas y una difusión corta controlable. Sin eso suena metálico y «de juguete».
6. **La latencia honesta se declara.** Los productos serios publican cifras: 0,84 ms (modo Live de Antares Advanced), 0–4 ms dinámicos (Waves Tune Real-Time), ≈2,9 ms (MetaTune Low Latency), 1–2 ms Classic / 4–7 ms Modern (UAD Auto-Tune Realtime), ≈24 ms (Graillon a 44,1 kHz). EPMO debe medir y publicar la suya por modo, sin cifras inventadas.
7. **El teclado debe mostrar la escala.** Notas dentro/fuera, raíz, nota detectada y nota destino visibles; Bypass y Remove por nota funcionando; Latch/Momentary claros. El bug reportado por Jorge (mayor/menor no cambiaba las notas) es exactamente lo que un productor detecta en 10 segundos.

---

## 2. Botón por botón del autotune profesional de referencia

Basado en el manual público de Auto-Tune Pro y su línea actual (Pro 11 / Advanced), contrastado con Waves, Slate, Auburn, Melda, Nuro y UAD.

| Control | Función exacta | Rango / unidades públicas | Comportamiento que debe ejecutar en EPMO |
|---|---|---|---|
| **Preset / 1-Lead Vocals** | Carga un conjunto completo de ajustes; el nombre con asterisco indica preset modificado | Lista por categorías; flechas anterior/siguiente | Al cargar, TODOS los controles y el estado visual se actualizan; modificar cualquier parámetro marca el preset como editado |
| **Tracking** | Cuánta variación de la forma de onda se tolera para seguir considerándola periódica (voz cantada) | 0–100, defecto 50 | Subir con voz ruidosa/aireada; bajar si hay clics o saltos de octava. Debe afectar la detección de verdad, medible con señal ruidosa |
| **Input Type** | Algoritmo optimizado por registro esperado | Soprano, Alto/Tenor, Low Male, Instrument, Bass Instrument | Cambia la ventana/rango de detección: graves necesitan periodo más largo. Elegir mal = errores de octava |
| **Learn (Input Type)** | Escucha la voz y deduce el registro automáticamente | Botón de aprendizaje | Al cantar unos segundos, selecciona el Input Type correcto y lo muestra |
| **Key** | Tonalidad de la canción (nota raíz) | 12 notas (C…B, con sostenidos/bemoles) | Junto con Scale define las notas destino; el teclado y la barra de notas se repintan al instante |
| **Scale** | Tipo de escala | Chromatic, Major, Minor, Harmonic Minor, Melodic Minor (jazz), Dorian, Phrygian, Lydian, Mixolydian, Locrian, Pentatonic Major/Minor, Blues, Whole Tone, Diminished, Arabic/legacy, personalizada | Cambiar Major↔Minor cambia las notas destino y lo visible en el teclado en vivo, incluso a mitad de nota |
| **Auto Key** | Detecta tonalidad y escala del audio y las aplica | Botón; detección mayor/menor | Analiza la pista/beat y fija Key+Scale; el usuario puede corregir a mano después |
| **Auto Mode** | Corrección automática en tiempo real hacia la nota de escala más cercana | Modo principal de grabación/efecto | Latencia baja declarada; responde a automatización y MIDI |
| **Graph Mode** | Edición gráfica nota por nota: curvas, líneas, objetos de nota, tiempo | Editor con zoom, herramientas línea/curva/tijera | Si se ofrece, debe editar de verdad; si no está completo, no fingir el botón |
| **Modern** | Algoritmo actual: limpio, natural incluso en ajustes extremos; Flex/Humanize/Formant activos | Interruptor de carácter | Corrección transparente con humanidad; es el modo por defecto recomendado |
| **Classic** | Algoritmo clásico tipo Auto-Tune 5: más brillante, ataque y transiciones más marcados a retune rápido | Desactiva Formant, Throat, Transpose, Flex-Tune y edición de tiempo en el original | En EPMO debe sonar distinto de forma medible (transición, vibrato residual, brillo) y atenuar con explicación los controles que no aplican |
| **Harmony Player** | Genera hasta 4 voces de armonía desde la voz corregida, disparables en vivo | Intervalo, formante, nivel, ancho, naturalize, transición, envolvente por voz; solo con escala cromática/mayor/menor en el original | Voces afinadas a la escala, sin latencia extra perceptible; si no está, no mostrarlo como activo |
| **Formant (on/off + perilla)** | Preserva las resonancias del tracto vocal al desplazar pitch; la perilla desplaza formantes sin cambiar la nota | 100 = neutro en la referencia visual; desplazamiento en semitonos en otros productos (±12, hasta ±24 en Nuro Xpitch) | Con formante preservado no hay efecto «ardilla»; mover la perilla oscurece/aclara el timbre sin desafinar |
| **Throat Length** | Longitud modelada de la garganta dentro de la corrección de formantes | Solo activo con Formant encendido | Más largo = más oscuro/pecho; más corto = más brillante/fino |
| **Transpose** | Desplaza todo el pitch además de la corrección | ±12 semitonos en pasos de semitono; «Conform to Scale» respeta la escala | Transpone sin salir de la tonalidad si Conform está activo |
| **Detune** | Cambia la referencia de afinación desde A=440 Hz | −100 a +100 cents, visible en cents o Hz | 432/440/444 Hz exactos en la salida; no es un efecto, es calibración |
| **Mix** | Mezcla seco/procesado | 0–100 % | Al bajar, se escucha la voz original mezclada sin cambio de nivel brusco |
| **Retune Speed** | Tiempo en llevar el pitch detectado a la nota destino | ms; 0 = instantáneo; 10–50 típico natural; guías prácticas 0–80+, algunos motores 0–400 | La curva debe ser musical (exponencial en cents), no lineal seca; es EL control del feeling |
| **Flex-Tune** | Zona de corrección alrededor de la nota: a más Flex, zona más pequeña y más gesto expresivo pasa | 0–100 | Con Flex alto, scoops y caídas intencionales no se «pegan»; cerca del centro sí corrige |
| **Humanize** | Retune más lento solo en la parte sostenida de notas largas | 0–100 | Notas cortas afinadas con retune rápido sin que las largas suenen estáticas |
| **Natural Vibrato** | Amplifica o reduce el vibrato ya presente | Bipolar (reducir ↔ amplificar); 0 = intacto | Reducir aplana sin invertir el vibrato; amplificar lo exagera sin crear nota nueva |
| **Create Vibrato (Advanced)** | Crea vibrato donde no existe | Forma (seno/sierra/cuadrada), Rate Hz, Onset Delay, Onset Rate, Variation, Pitch/Amplitude/Formant Amount | Vibrato musical 5–7 Hz que entra tras el ataque, no desde el primer milisegundo |
| **Medidor central (nota + cents)** | Nota de salida en grande y cuánto se está corrigiendo, −100 a +100 cents | Letra de nota + arco de cents | Muestra salida, no solo entrada; si la entrada está +50 cents aguda, el medidor marca −50 de corrección |
| **Hold (copo)** | Congela la indicación del medidor y la nota detectada en el teclado mientras se mantiene pulsado | Momentáneo | Es una ayuda visual de lectura, no congela el audio |
| **Advanced** | Muestra/oculta controles avanzados (vibrato creado, escala editable, MIDI) | Vista básica/avanzada; lo oculto sigue activo | Abrir Advanced no tapa perillas, medidor ni teclado; los ajustes ocultos siguen sonando |
| **Bypass por nota** | Esa nota pasa sin corrección | Tecla en naranja en el original | Entradas cercanas a esa nota salen tal cual, medible |
| **Remove por nota** | Esa nota deja de ser destino; se corrige a la siguiente nota de escala más cercana | Tecla en gris en el original | Permite crear escalas personalizadas quitando notas |
| **Latch / Momentary** | Latch: el clic cambia el estado y se queda. Momentary: solo mientras se mantiene pulsado | Interruptor de modo de teclado | Latch para configurar; Momentary para «tocar» la melodía en vivo |
| **Teclado** | Muestra pitch detectado en tiempo real y estado por nota/octava | En la referencia EPMO: C2–C6 con C3 destacado | Nota detectada, raíz y destino distinguibles; fuera de escala atenuadas |

Fuentes de esta tabla: manual público de Auto-Tune Pro [1], tutorial oficial Antares [2], análisis técnico del algoritmo [3], guía de uso con rangos [4].

---

## 3. Teclado, notas y calibración

### 3.1 Calibración y referencias
- Referencia estándar: **A4 = 440 Hz**. Detune −100…+100 cents permite trabajar a 432 Hz (−31,8 cents), 442 Hz (+7,9 cents) o 444 Hz (+15,7 cents) sin trucos [1].
- Fórmula que debe cumplir el motor: `cents = 1200 · log2(f_salida / f_destino)`. Objetivo de calibración EPMO: error ≤ ±1 cent en todo el rango vocal (la v2 ya midió 0,0–0,1 cents de A2 a A5 en pruebas offline; hay que mantenerlo en cada compilación).
- Frecuencias de referencia útiles: C2 65,41 Hz · C3 130,81 · C4 261,63 · A4 440 · C5 523,25 · C6 1046,50. El periodo de A2 es 9,09 ms y el de C2 15,29 ms: por eso los graves exigen ventana de detección más larga y la latencia crece en registros bajos (Waves lo documenta: latencia dinámica 0–4 ms según el pitch [5]).

### 3.2 Escalas que debe traer EPMO
Chromatic, Major, Minor (natural), Harmonic Minor, Melodic Minor, Dorian, Phrygian, Lydian, Mixolydian, Locrian, Pentatonic Major, Pentatonic Minor, Blues, Whole Tone, Diminished, Arabic (doble armónica: 1 ♭2 3 4 5 ♭6 7) y **personalizada nota por nota** con Bypass/Remove. Es el conjunto que hoy ofrecen Antares y competidores [6][7].

Fórmulas base (grados): Mayor 1 2 3 4 5 6 7 · Menor natural 1 2 ♭3 4 5 ♭6 ♭7 · Armónica menor 1 2 ♭3 4 5 ♭6 7 · Pentatónica mayor 1 2 3 5 6 · Pentatónica menor 1 ♭3 4 5 ♭7 · Blues 1 ♭3 4 ♭5 5 ♭7 [7].

### 3.3 Cómo se muestran las notas (requisito visual EPMO)
- Notas **dentro** de la escala: tecla normal (blanca/negra).
- Notas **fuera** de la escala: atenuadas, pero visibles.
- **Raíz**: punto/marca roja EPMO.
- **Nota detectada**: resaltado en vivo sobre la tecla.
- **Nota destino**: color distinto (naranja EPMO) cuando difiere de la detectada.
- **Bypass**: naranja; **Remove**: gris (convención del original [1], adoptable como lenguaje visual sin copiar su interfaz).
- Barra de texto con la escala activa: «Key: A · Scale: Minor · Notas: A B C D E F G». Esto hace imposible el bug de «cambié a menor y no se ve».
- El teclado del original solo se habilita con escalas de 12 notas y usa Set Major/Set Minor sobre cromática [1]; EPMO puede hacerlo mejor: teclado siempre activo con la escala pintada, que es lo que Jorge espera ver.

---

## 4. Física de la corrección vocal

### 4.1 Detección: YIN y autocorrelación
- YIN (de Cheveigné & Kawahara, 2002) usa función de diferencia cuadrática con normalización por media acumulada (CMNDF): toma el **primer** valle bajo un umbral (~0,1) para evitar el error de octava, desciende al mínimo local e interpola con parábola para periodo fraccionario. Errores medidos en implementaciones públicas: ≤0,2 cents en senos y dientes de sierra de 82–988 Hz sin errores de octava [8][9].
- La autocorrelación simple se confunde con el doble del periodo en voces ricas en armónicos; por eso YIN/pYIN con seguimiento (Viterbi o histéresis) es el estándar práctico [8][10].
- **Tracking** en lenguaje físico: umbral de periodicidad. Voz aireada/ruidosa necesita umbral relajado; demasiado relajado mete consonantes y ruido como si fueran notas.
- **Consonantes y sibilantes no tienen pitch.** Corregirlas produce ceceo y artefactos. Los motores buenos las detectan (energía aguda, cruces por cero, aperiodicidad) y dejan pasar el seco con crossfade manteniendo la corrección de la vocal vecina [10][11].
- Silencio: por debajo de ~−60 dB no se debe corregir nada; la salida sobre ceros debe ser cero exacto [11].

### 4.2 Desplazamiento: TD-PSOLA y formantes
- TD-PSOLA pone una marca por periodo glotal, corta granos Hann de ~2 periodos y los re-espacia a `periodo/ratio`. El contenido del grano no se estira: **la envolvente espectral (formantes) se conserva** y solo cambia la velocidad de pulsos [8][10][11].
- Marcas fraccionarias (sub-muestra) son obligatorias: redondear a la muestra entera acumula deriva de retardo, y una deriva de retardo **es** un error de pitch [10].
- Normalización por suma de ventanas (OLA) + igualación RMS lenta: nivel constante sin bombeo al corregir. Sin esto, cada corrección cambia el volumen y se pierde el empaste [10][11].
- Formantes típicos: F1 ≈ 250–800 Hz, F2 ≈ 600–2500 Hz, F3 ≈ 2000–3500 Hz según vocal y cantante; el «formante del cantante» vive en 2,8–3,2 kHz [12][13]. Desplazar formantes −1 a −2 semitonos engorda la voz sin cambiar la nota; +2 a +5 la aclara/achica [14].
- Modelo fuente-filtro: la glotis genera armónicos que caen ~−12 dB/octava y el tracto vocal los filtra con resonancias [12]. Por eso pitch y timbre se pueden mover por separado.

### 4.3 Curva de retune y vibrato
- Retune Speed es una constante de tiempo sobre el error en cents. Curva exponencial: rápido al principio, asentamiento suave. Lineal suena a «arrastre» mecánico.
- Vibrato cantado real: **5–7 Hz**, extensión típica **±50 cents** (hasta ±100 en ópera), con modulación de amplitud de ±1–3 dB [12][13][15]. El oído percibe el promedio, no los picos.
- Con retune ≤10 ms el vibrato se aplana (efecto duro buscado). Con 40 ms o más, el vibrato de 5–7 Hz sobrevive porque la corrección es más lenta que el ciclo de vibrato [4][16].
- Natural Vibrato correcto: escalar la desviación respecto al centro lento del vibrato, nunca invertirla. Targeting Ignores Vibrato evita que un vibrato ancho salte a la nota vecina [1].

### 4.4 El «empaste» que percibe Jorge
Lo que se oye como una especie de delay/reverb pegado es, en orden de importancia:
1. Granos PSOLA coherentes en fase solapándose (sin peine ni metal).
2. Formantes preservados: la vocal sigue siendo la misma vocal.
3. Nivel constante (sin bombeo de ±dB al cambiar de nota).
4. Consonantes intactas y ataques sin chasquido.
5. Difusión corta opcional (allpass de ~1–2 ms + cruce estéreo sutil) controlable, con silencio exacto en cero.
6. En la cadena completa: compresión en dos etapas y espacio con ducking (ver análisis Nuro Xvox de EPMO VOCAL), no dentro del afinador a lo bruto.

### 4.5 Latencias públicas por producto (cifras de fabricante/prensa, no medidas por EPMO)

| Producto | Latencia pública | Nota |
|---|---|---|
| Antares AutoTune Advanced (Live) | **0,84 ms** a 44,1 kHz | Solo latencia del plugin, sin buffer/interfaz [17][18] |
| Antares AutoTune (estándar) | **2,5 ms** (112 muestras a 44,1 kHz) | Latencia de núcleo declarada [18] |
| UAD Auto-Tune Realtime Classic | **1–2 ms** a 44,1 kHz | Según Input Type [19] |
| UAD Auto-Tune Realtime Modern | **4–7 ms** a 44,1 kHz | Modern cuesta más que Classic [19] |
| UAD Topline Vocal Tune | **≈0,4–0,65 ms** (31 muestras a 48 kHz) | Modo de monitoreo; la suite completa ≈2,9 ms [20] |
| Waves Tune Real-Time | **0–4 ms dinámicos** | Reporta 0 al host; el retardo real depende del pitch [5] |
| Slate MetaTune Low Latency | **≈2,9 ms** | Con Note Stabilizer: ≈283 ms (solo mezcla) [21][22] |
| Nuro Xpitch Realtime | «sin latencia detectable» (sin cifra) | Modo HQ para mezcla [23] |
| Graillon 3 | **≈24 ms** a 44,1 kHz | Se nota al monitorearse grabando [24] |
| MAutoPitch | No publica cifra única | Depende de buffer/host [25] |

Lección para EPMO: dos modos honestos (Recording / Mix HQ) con cifra medida y reportada al DAW. Prometer «0 ms» o «2–3 ms» sin contar la detección destruye la confianza, como pasó con la v1.

### 4.6 Decibeles y niveles que importan
- Entrada sana al afinador: picos entre −12 y −6 dBFS, sin clipping; el afinador va **primero** en la cadena, antes de compresión/EQ/efectos, una instancia por voz monofónica [4][16].
- Salida: nivel igualado al seco (±0,2 dB al cambiar de nota es un buen objetivo medible) y techo True Peak bajo 0 dBTP en la cadena completa.
- A/B honesto: igualar loudness antes de comparar; un «después» 3 dB más fuerte siempre «suena mejor» aunque no lo sea.

---

## 5. Qué hacen los videos y muestras que mejor suenan

### 5.1 Ajustes por género (consenso de guías y videos públicos)

| Estilo | Retune Speed | Flex-Tune | Humanize | Notas |
|---|---|---|---|---|
| Efecto duro (trap, hyperpop, T-Pain) | 0–5 ms | 0 | 0 | Escala exacta, menos notas = más efecto; vibrato destruido a propósito [14][16][26] |
| Urbano melódico / rap | 5–20 ms | 0–30 | 0–20 | Ajustado pero con movimiento [26][27] |
| Reguetón / afrobeats | 5–15 ms (hasta 30 si se busca humano) | Bajo | 10–20 | Pulido con toque del efecto [27][28] |
| Pop / R&B moderno | 10–25 ms | 10–40 | 10–50 | Apretado pero humano [4][16] |
| Natural / transparente | 25–50 ms | 20–60 | 20–60 | Corrección que no se nota [4][14] |
| Balada / acústico | 50–100 ms | 40+ | 30–70 | Solo atrapa lo que se desvía [14][28] |
| Coros / backing | 15–25 ms | 10–20 | 20–30 | Más agresivo que la voz principal para clavar armonías [16] |

### 5.2 Ejemplos concretos de muestras públicas
- Receta de artista publicada por la propia Antares (Lil Gotit): Input Alto, **Retune 8 ms, Tracking 40, Humanize 17, Modern, Natural Vibrato 0, Formant 100** [29]. Urbano duro pero no en cero absoluto.
- Demo Nuro Xpitch: Classic robótico con **Transition 0 ms y Strength 100 %**; natural invisible con **Transition 5–7 ms y Strength ≈60 %** [30]. Su Strength equivale a Amount: menos del 100 % conserva variación humana.
- Video en español estilo Feid: Retune **35 ms** para que deslice orgánico y **formantes −3 semitonos** para voz más ancha y oscura sin cambiar la nota [31].
- Waves en su blog: Note Transition por defecto 120 ms es demasiado lento para fraseo rápido; ~45 ms es el punto medio natural y ~20 ms ya cuantiza audible [32]. Para efecto duro: Correction 100 %, Note Transition 0,1–1 ms, Speed 0,1–10 ms [33].
- MetaTune: Speed 200–20 ms natural, 20–0 ms robótico, 0 a −3 ms efecto aún más duro; Sustain negativo preserva vibrato con retune rápido (ejemplo oficial: de 2 ms a 25 ms en notas sostenidas) y Note Stabilizer ignora notas más cortas que 40/80/200 ms para matar el flutter [22].
- Graillon: cuatro formas de suavizar según su manual: bajar Amount, subir Smooth, subir Snap Min (deja vivir el vibrato) o bajar Snap Max (defecto 8 semitonos) [24][34].
- MAutoPitch: Depth 100 % = máquina exacta, 30–60 % natural; Speed 90–100 % duro, 30–50 % natural; Keep Formants 100 % [25].

### 5.3 Patrón común de las buenas muestras
1. Key/Scale exactos primero, demostrados en pantalla.
2. Antes/después con bypass sobre el mismo loop.
3. Un solo control protagonista (Retune/Transition/Speed) moviéndose entre duro y natural.
4. Presets por género como punto de partida, no como jaula.
5. Nada de botones decorativos: todo lo que se toca se escucha.

---

## 6. Recomendaciones concretas para EPMO TUNE PRO

### 6.1 Valores por defecto al insertar (feeling inmediato)
- Modern, Amount 100 %, **Retune Speed 20 ms, Flex-Tune 25, Humanize 30**, Natural Vibrato 0, Tracking 50, Formant 100 (neutro, preservado), Transpose 0, Detune 440,0 Hz, Mix 100 %, Empaste 25.
- Input Type por Learn o Alto/Tenor por defecto; Key/Scale visibles y editables antes de cantar.
- Dos modos de latencia declarados: Recording y Mix HQ, con la cifra medida en la interfaz/guía.

### 6.2 Classic que se sienta (corrección pedida por Jorge)
- Transición más dura y ataque más pronunciado que Modern a igual Retune; brillo sutil; Flex/Humanize atenuados con explicación visible, no fingidos.
- Prueba obligatoria: misma entrada con vibrato ±50 cents a 5,5 Hz en Modern vs Classic con números de vibrato residual y tiempo de transición. Si no difieren, no se compila.

### 6.3 Lo que hay que implementar sí o sí
1. YIN/pYIN con histéresis anti-octava y ventana por registro; consonantes protegidas; silencio exacto.
2. TD-PSOLA con marcas fraccionarias, formantes preservados, OLA normalizado e igualación RMS.
3. Retune exponencial en cents + Flex (zona muerta suave) + Humanize (sostenidas) + Natural Vibrato sobre centro lento.
4. Teclado siempre pintado con escala, raíz, detectada y destino; Bypass/Remove/Latch/Momentary reales.
5. Amount independiente de Retune (lección Nuro/Melda: Strength/Depth ≠ velocidad).
6. Empaste controlable con difusión corta y silencio exacto en cero.
7. A/B con loudness igualado y compensación automática de ganancia.
8. Presets propios por género con los valores de la tabla 5.1 y nombres EPMO originales.
9. Auditoría botón por botón con prueba medible antes de cada compilación, y QA visual con capturas de todos los estados contra la imagen oficial de Jorge.

### 6.4 Qué evitar
- Latencias inventadas o «cero latencia» sin medir.
- Botones decorativos (Graph/Harmony fingidos), controles que no ejecutan, escalas que no se ven.
- Solapes en la interfaz, letras encimadas, logotipo sobrepuesto o deformado, plugin demasiado grande.
- Copiar interfaz, presets, nombres o algoritmos propietarios ajenos. Funciones y valores públicos sí; identidad EPMO siempre.
- Puerta de ruido que recorte voz suave y salto a cero al perder detección (warble): los dos errores que mataron el feeling de la v1 junto con la desalineación detector/audio.

---

## 7. Fuentes

1. Antares, *Auto-Tune Pro User Guide* (manual público): https://antares-web-frontend.sfo3.cdn.digitaloceanspaces.com/documentation/pdfs/Auto-Tune_Pro_User_Guide.pdf
2. Antares, tutorial oficial Auto-Tune Pro X: https://www.antarestech.com/blog/auto-tune-pro-x-tutorial-overview
3. TechOpt, *The Auto-Tune Algorithm: Science and Engineering*: https://www.techopt.io/music-production/the-auto-tune-algorithm-science-and-engineering
4. Major Mixing, *How to Use Auto-Tune: Best Settings & Steps*: https://majormixing.com/how-to-use-auto-tune-as-a-pro/
5. Waves Tune Real-Time, manual (latencia dinámica 0–4 ms, Speed/Note Transition 0,1–800 ms): https://itsmanual.com/waves/tune-real-time-plugin/
6. Antares, *AutoTune 2026 User Guide* (lista de escalas): https://antares-web-frontend.sfo3.cdn.digitaloceanspaces.com/documentation/pdfs/AutoTune_2026_User_Guide.pdf
7. NameOnTheBeat, *Types of Scales in Music*: https://nameonthebeat.com/en/blogs/alles-over-beats/types-of-scales
8. Timothy Place / DspTap, *Three ways to move a pitch: yin.h, psola.h, pvoc.h*: https://timothy.place/TapTools/machine/pitch.html
9. William Chang, *How Cover Me works* (YIN + PSOLA explicados): https://williamc.me/projects/cover-me/how-it-works/
10. HelixTune README (YIN+Viterbi, TD-PSOLA, formantes LPC, consonantes): https://github.com/gptmadeit/helixtune/blob/HEAD/README.md
11. Sample Mods, *Pitch Snap* (YIN + TD-PSOLA en tiempo real, suelo de silencio −60 dB): https://samplemods.com/knob-fx/pitch-snap/
12. DataField, *Physics of Music, Chapter 9: The Voice as Instrument*: https://datafield.dev/physics-of-music/chapter-09-voice-as-instrument/key-takeaways.html
13. Sundberg, *Acoustic and psychoacoustic aspects of vocal vibrato* (KTH): https://www.speech.kth.se/qpsr/1994/1994_35_2-3_045-068.pdf
14. New Goat Audio, *Auto-Tune, Pitch & Formants cheat sheet*: https://newgoataudio.com/cheatsheets/autotune-pitch-shifting
15. PMC, *The role of auditory feedback in sustaining vocal vibrato*: https://pmc.ncbi.nlm.nih.gov/articles/PMC1769352/
16. Music Production Wiki, *Vocal Tuning Guide* (tabla por género): https://musicproductionwiki.com/articles/vocal-tuning-guide
17. AudioNewsRoom, *Antares AutoTune Advanced* (Live 0,84 ms): https://audionewsroom.net/2026/09/antares-autotune-advanced-a-rebuilt-algorithm-a-new-vibrato-engine-and-a-450-question.html
18. Antares, *Best Pitch Correction Plugins 2026* (0,84 ms Live; 2,5 ms núcleo): https://www.antarestech.com/blog/best-pitch-correction-plugins-2026
19. Universal Audio Help, *Managing Latency in UAD Console* (Classic 1–2 ms, Modern 4–7 ms): https://help.uaudio.com/hc/en-us/articles/43460658366612-Managing-Latency-in-UAD-Console-for-Apollo-the-DAW
20. Sean Kim, *UAD Topline Vocal Tune Review* (31 muestras): https://blog.imseankim.com/uad-topline-vocal-tune-review-31-sample-latency-auto-tune-challenger-2026/
21. Slate Digital Support, *MetaTune Latency FAQs* (≈2,9 ms / ≈283 ms): https://support.slatedigital.com/hc/en-us/articles/4410723092115-MetaTune-Latency-FAQs
22. Slate Digital Docs, *MetaTune* (Speed, Sustain, Note Stabilizer): https://docs.slatedigital.com/MetaTune/MetaTune.html
23. Nuro Audio, *Xpitch Pro*: https://nuroaudio.com/pages/xpitch-pro
24. Tissimo, *Free Pitch Correction Plugins Compared* (Graillon ≈24 ms, Smooth/Inertia/Snap): https://tissimo.co/articles/pitch-correction-plugins-compared-graillon-x42-autotune-and-more
25. Born Creative Audio, *MAutoPitch: Free Autotune Settings* (Depth/Speed/formantes): https://borncreativeaudio.com/blog/mautopitch
26. ArmonAI, *Auto-Tune y Melodyne: corrección y uso creativo* (tabla por género en español): https://armonai.app/es/mezcla/auto-tune-y-melodyne
27. BChillMix, *Velocidad de Retune y Humanize de Auto-Tune*: https://bchillmix.com/es/blogs/news/auto-tune-settings-explained-retune-speed-and-humanize
28. Kelvin Moor, *Autotune natural* (tabla por estilo en español): https://kelvinmoor.com/es/autotune-natural
29. Antares/@autotune, receta pública Lil Gotit (Retune 8, Tracking 40, Humanize 17): https://www.instagram.com/reel/DVgvZzTkfEI/
30. Nuro Audio, demo pública Xpitch (Transition 0 ms/Strength 100 % vs 5–7 ms/≈60 %): https://www.facebook.com/reel/1304221264815939/
31. Mera Producer, tutorial estilo Feid (Retune 35 ms, formantes −3 st): https://www.instagram.com/reel/DfYE06hv0rm/
32. Waves, *Pitch Correction: How to Keep Vocals Sounding Natural*: https://www.waves.com/how-to-correct-vocal-pitch-more-naturally
33. Waves, *The Music Theory Behind Vocal Tuners and Harmonizers*: https://www.Waves.com/music-theory-for-vocal-tuners-harmonizers
34. Auburn Sounds, *Graillon 3*: https://www.auburnsounds.com/products/Graillon.html
