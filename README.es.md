# DOLPHIN BLUE - RECOMP

Recompilación estática de **Dolphin Blue** (Sammy Atomiswave, 2003) para Windows y Linux.
Hecho por **Pocket_lucho** con Claude. [Read in English](README.md)

El código máquina SH-4 del juego se traduce por adelantado a C++ (una función por bloque) y se compila
a código nativo. El resto del hardware de Atomiswave (gráficos PowerVR2, sonido AICA, controles, cartucho
cifrado) lo pone la base común que comparte con Virtua NBA, The House of the Dead 2 y Virtua Tennis:
[DC-PC-Base-comun](https://github.com/PocketLucho/DC-PC-Base-comun) (el submódulo `base/`), que ahora también
emula el Atomiswave: 16 MB de memoria principal, BIOS de 128 KB en flash, el cartucho cifrado y los mandos Maple.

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
   * arranca el juego hasta su punto de entrada y decodifica todo su programa a C++ (~76.000 bloques, segundos),
   * lo compila en `dblue_game.dll` (de 3 a 15 minutos según la CPU),
   * borra los fuentes generados.
4. Ejecuta **`DolphinBlue-Recompiled.exe`**. Esc (o Back+Start en el mando) abre el menú.

## Primeros pasos (Linux x86_64 / SteamOS)

Descarga `DolphinBlue-Recomp-linux-x64.tar.gz`, descomprímelo, copia la ROM y la BIOS como arriba, ejecuta una vez
`./build_game.sh` y juega con `./DolphinBlue.sh`. No hay que instalar nada: si no hay compilador de C++ (SteamOS),
el constructor descarga uno portátil (Zig) en su propia carpeta. En SteamOS hazlo en el Modo Escritorio y después
añade `DolphinBlue.sh` a Steam como juego que no es de Steam. Más detalles en `LEEME-linux.txt` dentro del paquete.

## Versiones

Al subir una etiqueta `v*`, `.github/workflows/release.yml` compila los dos paquetes y los publica como release.

## Funciones

* Rendimiento nativo (código recompilado, sin JIT) e intérprete exacto para lo que no esté precompilado.
* Arranca sin BIOS después del primer arranque (instantánea `data/dblue_boot_us.state`).
* OpenGL, Vulkan o **DirectX 11** (Windows). "Transparencias precisas" desactivable y **ajuste automático de
  calidad** (baja la resolución interna si el PC va justo) para gráficas modestas, y los arreglos de profundidad
  para Intel de la base.
* Ajustes > Juego: juego libre, idioma del juego (japonés, inglés, español, portugués, italiano) y región, escritos
  en los ajustes del propio juego en su SRAM.
* Panorámico 16:9: los fondos 3D llenan la pantalla ancha; las imágenes a pantalla completa quedan en 4:3
  con bandas negras.
* Trucos: vidas infinitas de los jugadores 1 y 2. Estados guardados, capturas, actualizador, juego en red.
* Icono y lanzador propios; menús en español e inglés.

## Versiones

Al subir una etiqueta `v*`, `.github/workflows/release.yml` compila los dos paquetes
(`base/tools/package_windows.sh dblue`, `base/tools/package_linux.sh dblue`) y los publica.

## Compilar desde el código

```
git clone --recursive https://github.com/PocketLucho/Dolphin-Blue---Recomp
LLVM_MINGW=/ruta/a/llvm-mingw-20251104-ucrt-ubuntu-22.04-x86_64 base/tools/package_windows.sh dblue dist
base/tools/package_linux.sh dblue dist
```

Todo lo propio de este juego está en `dblue/` (`game.env`, el perfil `game/game.cpp`, `seeds.txt`, icono,
documentos). Notas técnicas: [dblue/docs/TECHNICAL.md](dblue/docs/TECHNICAL.md); historial:
[dblue/docs/STATUS.es.md](dblue/docs/STATUS.es.md).

## Aspectos legales

* Licencia **GNU GPL v2** (ver `LICENSE`; la base deriva de Flycast).
* Dolphin Blue es © Sammy. Este proyecto no está afiliado ni respaldado por Sammy ni Sega.
* `dblue/seeds.txt` sólo lista direcciones de puntos de entrada de código, para guiar al decodificador.
