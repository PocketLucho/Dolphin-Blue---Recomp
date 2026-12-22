# Estado — Dolphin Blue Recomp

Última actualización: 2026-12-05

Proyecto creado a partir de [Virtua NBA - Recomp](https://github.com/PocketLucho/Virtua-NBA---Recompilation)
(su historial de desarrollo está en ese repositorio). Aquí sólo lo propio de Dolphin Blue / Atomiswave.

## Funciona

- **El juego completo en el ejecutor AOT**: arranque, attract, selección, partida con disparos, saltos, bombas,
  pérdida de vidas y fin de partida, con el código recompilado (~77.500 bloques).
- **Verificación**: traza por intervalos (registros, PC, ciclos, planificador, hash de RAM) de la build AOT contra el
  dynarec de Flycast durante 3.600 fotogramas (27,5 millones de intervalos): registros idénticos en todas las
  líneas. El hash de RAM difiere en 27 de 6.735 muestras y vuelve a coincidir: es la misma sensibilidad a la
  velocidad del host que ya tenía Virtua NBA (Flycast contra sí mismo con distinta carga hace lo mismo).
  Con las semillas nuevas (77.536 bloques, bus propio de Atomiswave) se repitió: registros y RAM idénticos en las
  6.686 muestras.
- **Arranque sin BIOS**: instantánea en el punto de entrada (`data/dblue_boot.state`, ~1 MB). El juego sólo lee
  8 bytes de la cabecera de la BIOS después de arrancar.
- **Trucos**: vidas infinitas del jugador 1 (0x0C2486C8) y del jugador 2 (0x0C2486CC), ambos comprobados en una partida a dos.
- **Menú** propio (lanzador + pausa) con aspecto submarino y delfín, icono propio, textos en español e inglés.
- **Bus "área 0" propio de Atomiswave** en lugar del despachador multi-sistema de Flycast.

## Lo que hubo que adaptar de Virtua NBA (NAOMI → Atomiswave)

- **Memoria**: 16 MB de RAM principal en lugar de 32 MB. El ejecutor y el módulo del juego ya usaban la máscara de
  RAM en tiempo de ejecución; la instantánea y los volcados usan `RAM_SIZE`.
- **Carga del cartucho**: la BIOS copia por DMA la cabecera (0x100 bytes) y el programa (0x35FC60 bytes desde el
  desplazamiento 0x100 de la EPR, descifrado por el cartucho) a 0x0C010000 y salta a 0xAC010000. Medido con el
  nuevo `VNBA_DMA_LOG` para cartuchos Atomiswave.
- **BIOS**: 128 KB de flash (mitad inferior protegida con el código de arranque, mitad superior con los ajustes
  de la placa, que va dentro del estado de la máquina). Una sola BIOS y sin región: una sola instantánea y sin
  selector de región en el menú.
- **Segmento de direcciones**: el juego corre en P1 (0x8C......), no en P0 como Virtua NBA. Con la generación
  antigua (todo en P0) ningún bloque coincidía y todo iba por el intérprete; ahora cada bloque se genera para el
  segmento en el que se ejecuta.
- **FPSCR**: el juego usa redondeo al más cercano (RM=0); Virtua NBA usaba RM=1. Los bloques se generan con
  `GAME_FPSCR_DEFAULT`.
- **Panorámico**: Virtua NBA tenía un 16:9 nativo parcheando la cámara del juego; Dolphin Blue no, así que la
  opción usa el panorámico genérico de Flycast (experimental) y está desactivada por defecto. Un 16:9 nativo se
  ha descartado: los personajes, enemigos y marcadores son sprites 2D colocados en coordenadas de pantalla de
  640 píxeles (sólo el fondo es 3D), y cambiar las constantes de aspecto 4/3 del programa no cambia la imagen.
- **Portátiles**: la resolución interna tiene las opciones Steam Deck (800 líneas) y Legion Go S (1200 líneas,
  pantalla 1920x1200). La primera vez que arranca en una pantalla de 1280x800 o 1920x1200 elige la suya y se pone
  en pantalla completa, creando la ventana ya del tamaño de la pantalla (también sin gestor de ventanas).
  Comprobado en una pantalla virtual de 1920x1200: imagen 4:3 de 1600x1200 centrada.

- **Idioma, región y free play** (2026-12-05): son ajustes del propio juego (menú de pruebas, librería sx de Sammy)
  guardados en la SRAM con CRC-32. El menú los escribe en cada arranque. Comprobado: historia en español e inglés,
  "FREE PLAY" en pantalla. Se corrigió además que la instantánea de arranque pisaba la SRAM guardada del jugador.
- **Panorámico**: las capas 2D planas que cubren los 640 píxeles (bandas negras, velos de color) se estiran 4/3.
- **Programa nativo retirado** del repositorio y de los paquetes: sigue en desarrollo en Virtua NBA.

## Pendiente

1. Probar en una Legion Go S real (el flujo de SteamOS sin compilador se comprueba en la CI con Arch Linux).
2. Cobertura: probar el final del juego (las sesiones de cobertura llegan a fases avanzadas, no al final).

## Base común (2026-12-22)

- **Dolphin Blue pasa a la base común** (rama `base-comun`; submódulo `base/` = DC-PC-Base-comun). La base ha
  aprendido el Atomiswave (`Board::Atomiswave`): 16 MB de RAM, BIOS en flash de 128 KB (mitad superior con los
  ajustes, `.nvmem2` y dentro del estado), cartucho cifrado (clave 0x40) por PIO y por DMA, dos mandos Sega en los
  buses Maple A y B, monedas y salidas en 0x00600000. El perfil dice además el segmento del código (P1) y el FPSCR
  del juego (RM=0), que usa el generador.
- Probado en Linux: arranque con la BIOS, instantánea, constructor (76.187 bloques), atracción en inglés con
  FREE PLAY, segundo arranque sin BIOS y partida con el mando virtual (disparos, puntos).
- Trae de la base: DirectX 11, transparencias rápidas, ajuste automático de calidad, arreglos para Intel,
  actualizador, juego en red y estados.
- Panorámico 16:9 (Ajustes > Vídeo, activado por defecto): el juego no se toca; la imagen conserva sus
  proporciones y se ve lo que el juego dibuja más allá de los bordes 4:3 (el fondo 3D llena el 16:9). Las capas
  2D de color liso que cubren los 640 píxeles (bandas, velos) se ensanchan; las imágenes a pantalla completa
  (título, escenas de la historia) quedan en 4:3 con bandas negras (`vnba_fullwidth_widen` en la base).
  Probado en Linux en los dos modos. Los personajes y enemigos son sprites del juego en 640 píxeles: aparecen
  en el borde de la zona 4:3.
- Pendiente: probar en Windows.
