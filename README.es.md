# DOLPHIN BLUE - RECOMP

Recompilación estática de **Dolphin Blue** (Sammy Atomiswave, 2003) para Windows y Linux.
Hecho por **Pocket_lucho** con Claude. [Read in English](README.md)

El código máquina SH-4 del juego se traduce por adelantado a C++ (una función por bloque) y se compila
a código nativo. El resto del hardware de Atomiswave (gráficos PowerVR2, sonido AICA, controles, cartucho
cifrado) lo pone un fork de [Flycast](https://github.com/flyinghead/flycast).

Usa como base lo publicado en [Virtua NBA - Recomp](https://github.com/PocketLucho/Virtua-NBA---Recompilation):
recompilador, ejecutor, arranque sin BIOS, lanzador y menú de pausa, constructor y empaquetado. Está adaptado a
Atomiswave, una derivada de NAOMI con la mitad de memoria principal (16 MB en vez de 32 MB), una BIOS de 128 KB en
memoria flash y sus propios buses de cartucho y de controles.

Si quieres apoyarme: https://buymeacoffee.com/pocket_lucho

## Qué necesitas

* Tu propio romset de **Dolphin Blue** (`dolphin.zip`, nombre de MAME).
* La **BIOS de Atomiswave** (`awbios.zip`), sólo para el primer arranque (crea una instantánea). También vale un
  romset "merged" que ya lleve `bios0.ic23` dentro de `dolphin.zip`. Después arranca directamente en el código del
  juego, sin BIOS.
* Windows 10/11 de 64 bits, o Linux x86_64 (glibc 2.35+: SteamOS 3, Ubuntu 22.04 o posterior, Fedora, Arch...).

**Ni este repositorio ni las versiones publicadas incluyen código, gráficos, sonido o BIOS del juego.**
El código recompilado se genera en tu PC a partir de tu ROM.

## Primeros pasos (Windows)

1. Descarga el zip de la versión y descomprímelo.
2. Copia `dolphin.zip` en `roms\` y `awbios.zip` en `data\`.
3. Ejecuta **`CONSTRUIR_JUEGO.bat`** (una vez). Este programa:
   * descarga el compilador gratuito [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (180 MB, sólo la
     primera vez, comprobado con SHA-256),
   * arranca el juego hasta su punto de entrada y decodifica todo su programa a C++ (~77.500 bloques, segundos),
   * lo compila en `dblue_game.dll` (de 3 a 15 minutos según la CPU),
   * borra los fuentes generados.
4. Ejecuta **`DolphinBlue-Recompiled.exe`**. Tab o el menú abre las opciones.

## Primeros pasos (Linux x86_64 / SteamOS)

Descarga `DolphinBlue-Recomp-linux-x64.tar.gz`, descomprímelo, copia la ROM y la BIOS como arriba, ejecuta una vez
`./build_game.sh` y juega con `./DolphinBlue.sh`. No hay que instalar nada: si no hay compilador de C++ (SteamOS),
el constructor descarga uno portátil (Zig) en su propia carpeta. En SteamOS hazlo en el Modo Escritorio y después
añade `DolphinBlue.sh` a Steam como juego que no es de Steam. Más detalles en `LEEME-linux.txt` dentro del paquete.

## Versiones

Al subir una etiqueta `v*`, `.github/workflows/release.yml` compila los dos paquetes y los publica como release.

## Funciones

* Rendimiento nativo (código recompilado, sin JIT) y respaldo exacto al ciclo para lo no precompilado. Comprobado
  contra Flycast: registros de la CPU idénticos en cada intervalo de una partida de 3.600 fotogramas
  (27,5 millones de intervalos).
* Arranque sin BIOS con una instantánea tomada en el punto de entrada del juego (`0xAC010000`).
* Trucos integrados: vidas infinitas para el jugador 1 y el jugador 2.
* Lanzador y menú de pausa propios (el mismo motor que Virtua NBA / Planet Harriers - Recomp, con aspecto
  submarino): páginas Partida, Vídeo, Audio, Trucos y Sistema, manejo con teclado y mando, en español e inglés.
  Los ajustes completos de Flycast siguen en Sistema > Ajustes avanzados (asignar botones, juego online).
* Antialiasing FXAA (DirectX 11 / OpenGL) además del supermuestreo (resolución interna).
* Portátiles: la resolución interna tiene las opciones **Steam Deck** (800 líneas) y **Legion Go S** (1200 líneas,
  pantalla de 1920x1200), que usan justo la altura de su pantalla. La primera vez que arranca en una pantalla de
  1280x800 o 1920x1200 elige la que toca y se pone en pantalla completa (se puede cambiar en Vídeo).
* 16:9 opcional (experimental): el panorámico de Flycast, que dibuja lo que queda fuera del 4:3 en vez de recortarlo.
* Ordenación de transparencias por píxel por defecto (agua, humo, explosiones), con vuelta automática.
* Juego online con el netcode de rollback GGPO de Flycast (experimental; los dos jugadores necesitan la misma
  versión y el mismo romset).

## Compilar desde el código

Ver [README.md](README.md#building-from-source) y [vnba/docs/TECHNICAL.md](vnba/docs/TECHNICAL.md).
Todo lo específico de este juego y de la placa está en [`core/game_config.h`](core/game_config.h); el prefijo
interno `vnba` viene del proyecto de Virtua NBA y se ha mantenido a propósito.
Historial de desarrollo: [vnba/docs/STATUS.es.md](vnba/docs/STATUS.es.md).

## Avance de la fase 2: DolphinBlue-Native

Los paquetes incluyen también `DolphinBlue-Native` (`.exe` en Windows), el programa propio del proyecto:
ventana, imagen OpenGL (FXAA), sonido, teclado/mando, archivo de ajustes (`dblue.ini`), estados guardados,
trucos y los mismos menús. La emulación de la placa Atomiswave sigue siendo la de Flycast, cargada como
biblioteca (`dblue_core`), y se va sustituyendo por partes (el controlador de interrupciones, los
temporizadores, el DMA del SH-4 y el bus "área 0" de Atomiswave ya son propios, `core/vnba/board`). Usa el mismo
`libdblue_game.so` / `dblue_game.dll` que genera el constructor. Un segundo mando es el jugador 2. Aún no tiene:
juego online, reasignar botones, DirectX/Vulkan.
Teclas: flechas, Z X C V (botones 1-4), Intro (start), 5 (moneda), Esc/Tab (menú), F11 (pantalla completa).
Mando: A B X Y = botones 1-4, Back = moneda, Guide o Back+Start = menú.

## Aspectos legales

Fuentes del menú: Orbitron y Rajdhani, licencia SIL Open Font 1.1 (`core/ui/vnba/fonts`).

* Licencia **GNU GPL v2** (heredada de Flycast, ver `LICENSE`).
* **No contiene material con copyright de Sammy ni de Sega**: ni ROM, ni BIOS, ni gráficos, sonidos, música o
  código del juego traducido. Gráficos, sonido y música se leen siempre en tiempo de ejecución de la ROM del
  usuario; el código recompilado (`dblue_game.dll` / `libdblue_game.so`) y la instantánea de arranque se generan en
  el PC del usuario y **no deben redistribuirse**.
* `vnba/builder/dblue_seeds.txt` sólo contiene direcciones de puntos de entrada de código.
* "Dolphin Blue", "Sammy", "Atomiswave" y "SEGA" son marcas de sus propietarios y sólo se usan para indicar con qué
  es compatible este software. El proyecto no está afiliado ni respaldado por ellos.
* Esto no es asesoramiento legal.
