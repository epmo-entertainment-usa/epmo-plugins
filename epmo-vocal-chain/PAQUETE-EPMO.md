# Paquete de plugins EPMO (Windows VST3)

Identidad: gris rack cepillado, rojo del ojo, negro, plateado; logo EPMO en
esquina sin deformar; interfaz en español; sin marcas ni diseños ajenos.

## Línea de nombres y estado
| Plugin | Función | Estado |
|---|---|---|
| EPMO VOCAL (VOCAL CHAIN) | Cadena vocal completa | **v1 compilada y verificada** |
| EPMO MASTER | Masterización + medición LUFS/TP | **v1 compilada y verificada** |
| EPMO TUNE | Autotune independiente (mismo DSP del módulo) | v2, reutiliza DSP |
| EPMO MIC | Emulador de micrófonos | v2, reutiliza DSP |
| EPMO PREAMP | Preamp/sabores de consola | v2, reutiliza DSP |
| EPMO COMP | Compresor FET/óptico/VCA | v2, reutiliza DSP |
| EPMO EQ | EQ preciso/carácter/pasivo vintage | v2, reutiliza DSP |
| EPMO REVERB | Sala/Placa/Cámara/Hall | v2, reutiliza DSP |
| EPMO ECHO | Delay digital/cinta | v2, reutiliza DSP |
| EPMO CLEAN | Anti-zumbido + ruido + de-esser | v2, reutiliza DSP |
| EPMO STUTTER | Stutters sincronizados, arrastrar al DAW | v2 (módulo ya en VOCAL) |
| EPMO RISER | Reverb invertida, arrastrar al DAW | v2 (módulo ya en VOCAL) |
| EPMO CONSOLE | Consola master espacial 3D | siguiente, diseño abajo |
| EPMOTRONIC | Sintetizador/efectos electrónicos | futuro |
| EPMO SYNTH | Wavetable 3 osciladores | futuro |

Prioridad de construcción: 1) VOCAL y MASTER v1 en Windows, 2) CONSOLE,
3) individuales TUNE/MIC/COMP (los más vendibles), 4) resto, 5) EPMOTRONIC/SYNTH.

## Modelo comercial (definido por Jorge)
Plugins independientes vendibles por separado, perfeccionados fieles a cada
imagen propuesta y al sonido real; y paquete completo EPMO CONSOLE con todos
los plugins integrados en el ecosistema. La consola no es obligatoria para
usar los independientes. Mismo motor DSP compartido en ambos formatos.

## EPMO CONSOLE (diseño — base del ecosistema)
Visión confirmada de Jorge: abrir EPMO CONSOLE dentro de Cubase/FL Studio
como plugin principal (y versión Standalone) y dentro de ella integrar por
canal los módulos EPMO (MIC, PREAMP, EQ, COMP, TUNE, CLEAN, REVERB, ECHO,
STUTTER, RISER), enrutar la voz, crear buses de efectos compartidos
(reverb/delay) y canales de grupo, y dar salida directa ya procesada al DAW
con espacial 3D y master. Estética sobria gris/negro/plateado con acentos
rojos, sin botones de colores; logo EPMO en esquina.
Arquitectura: DSP compartido como módulos reutilizables (un mismo motor para
cada plugin individual y para los inserts de la consola), estado por canal
serializable y buses internos. Límites honestos v1: módulos internos EPMO
solamente (sin hosting de VST de terceros), enrutado dentro del plugin sobre
el bus estéreo del DAW (sin multicanal real del host) y sin Atmos real
(licencia Dolby); espacialidad 3D simulada WIDTH/DEPTH/HEIGHT.

## Parámetros clásicos usados (sin marcas en la interfaz)
- FET: ataque 20–800 µs, release 50–1100 ms, ratios hasta 20:1 y modo
  todo-a-la-vez con distorsión; óptico: ataque ~10 ms y release en dos
  etapas dependiente del programa; VCA: limpio con rodilla media.
- EQ pasivo vintage: graves escalonados 20/30/60/100 Hz con boost+atten
  simultáneos; americano: frecuencias escalonadas; británico: Q precisa.
- Cinta: saturación suave con bump de graves y caída de agudos (MASTER),
  eco de cinta con wow/flutter y feedback saturado (VOCAL).
- Micrófonos: curvas por carácter con patrón polar simulado.
- Autotune: detección en tiempo real, velocidad/cantidad/formante y
  teclado de escala en vivo.
