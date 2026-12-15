# QA visual EPMO TUNE PRO — correr en cada compilación

Orden de Jorge (14 dic 2026): revisar cada detalle visual para no repetir
errores en cada compilación. Patrón: portada oficial
`~/workspace/user/files/1000560590_0_e9sr.webp`.

## Cómo capturar

```
cd ~/workspace/epmo-tune/build
make -j4 EPMOTuneProUiSnapshot
xvfb-run -a ./EPMOTuneProUiSnapshot_artefacts/Release/EPMOTuneProUiSnapshot \
  ~/workspace/epmo-tune/capturas-v2
```

13 estados: principal A Mayor, A Menor, Advanced abierto, Graph,
Advanced+Graph, Modern, Classic, preset cargado, expandida 1280×800,
mínima 832×520, menús Key/Scale/Input.
Nota: los popups de menú son ventana aparte y no salen en la captura del
editor (ui-11..13 idénticas a la principal); verificar menús en Cubase.

## Qué mirar en cada captura (de verdad, una a una)

1. Distribución de la portada: ojo, 1-Lead Vocals fijo, título, Tracking,
   Input Type + Learn, Key, Scale + Auto Key, preset central, Auto/Graph,
   Modern/Classic con punto rojo, Harmony Player, Formant/Transpose/
   Detune Hz+cents/Mix; centro Retune/Humanize grandes, Flex/Vibrato
   abajo, medidor circular nota roja + Hold/copo + escala −100..+100;
   Advanced centrado; Bypass/Remove izquierda, Latch con candado derecha;
   teclado C2–C6.
2. Cero solapes: botones, letras, fondo, zona sobre el teclado, textos
   cortados o encimados al abrir Advanced/Graph/menús.
3. Perillas alineadas, escalas legibles, valores sin tapar (la línea de
   latencia no tapa los valores de Advanced).
4. Medidor: nota destino y cents legibles y fieles al audio.
5. Logotipo EPMO idéntico e integrado, sin parche, sin deformar, nítido.
6. Colores EPMO: negro/gris cepillado/rojo/plateado. Nada de celular.
7. Classic: Flex/Humanize/Vibrato/Formant/Transpose atenuados de verdad;
   Modern: todos activos. Barra inferior lo dice.
8. Teclado: escala visible, fuera atenuadas, raíz punto rojo sin tapar
   etiquetas C, detectada roja, destino naranja, Mayor↔Menor cambia.
9. Tamaño manejable en Cubase: inicial 1024×640, mínima 832×520,
   expandida 1280×800, Advanced expande sin tapar el teclado.

## Errores pasados a no repetir

- Solapes sobre el teclado y letras encimadas al abrir parámetros (v1).
- Escala que no se veía; Mayor/Menor sin cambio visible (v1, Jorge).
- Logotipo sobrepuesto en una esquina perdiendo detalle.
- Plugin demasiado grande en Cubase (v1).
- Botones sin función o que parecen activos sin estarlo (Modern/Classic).
- Asterisco de preset siempre puesto (fingía «modificado»): retirado.
- Nombre del preset pisando «1-Lead Vocals»: corregido 14 dic noche.
- Valores de Advanced tapados por la línea de latencia: corregido.
- Punto de raíz sobre las etiquetas C2–C6: corregido.
