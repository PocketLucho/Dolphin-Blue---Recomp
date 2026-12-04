# Estado — Dolphin Blue Recomp

Última actualización: 2026-12-04

Proyecto creado a partir de [Virtua NBA - Recomp](https://github.com/PocketLucho/Virtua-NBA---Recompilation)
(su historial de desarrollo está en ese repositorio). Aquí sólo lo propio de Dolphin Blue / Atomiswave.

## Funciona

- **El juego completo en el ejecutor AOT**: arranque, attract, selección, partida con disparos, saltos, bombas,
  pérdida de vidas y fin de partida, con el código recompilado (~55.000 bloques).
- **Verificación**: traza por intervalos (registros, PC, ciclos, planificador, hash de RAM) de la build AOT contra el
  dynarec de Flycast durante 3.600 fotogramas (27,5 millones de intervalos): registros idénticos en todas las
  líneas. El hash de RAM difiere en 27 de 6.735 muestras y vuelve a coincidir: es la misma sensibilidad a la
  velocidad del host que ya tenía Virtua NBA (Flycast contra sí mismo con distinta carga hace lo mismo).
- **Arranque sin BIOS**: instantánea en el punto de entrada (`data/dblue_boot.state`, ~1 MB). El juego sólo lee
  8 bytes de la cabecera de la BIOS después de arrancar.
- **Trucos**: vidas infinitas del jugador 1 (0x0C2486C8) y del jugador 2 (0x0C2486CC), ambos comprobados en una partida a dos.
- **Menú** propio (lanzador + pausa) con aspecto submarino y delfín, icono propio, textos en español e inglés.
- **Bus "área 0" propio de Atomiswave** (fase 2) en lugar del despachador multi-sistema de Flycast.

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
  opción usa el panorámico genérico de Flycast (experimental) y está desactivada por defecto.

## Pendiente

1. Panorámico nativo (buscar los literales de aspecto de la cámara del juego, como en Virtua NBA).
2. Cobertura: más sesiones con entradas aleatorias para ampliar `dblue_seeds.txt` (fases avanzadas).
3. Programa nativo (fase 2): segundo jugador.
