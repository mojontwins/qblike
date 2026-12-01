# QBLike

[English](#english) · [Español](#español)

---

## English

A **QBasic 1.1** compatible programming environment for native Windows and Linux,
built on [dos-like](https://github.com/mattiasgustavsson/dos-like) by Mattias Gustavsson.

![QBLike](img/welcome.jpg)

It is a clean-room reimplementation: it contains no Microsoft code. It was written from the language
documentation and from the observable behavior of QBasic.

- **Same language**: `%` `&` `!` `#` `$` types, `TYPE`, `SUB`/`FUNCTION` with pass by reference,
  `DEF FN`, `GOSUB`, `ON ERROR`, `SELECT CASE`, `DATA`, sequential, random and binary files,
  `PRINT USING`, etc.
- **Same behavior**: `PRINT`/`STR$` number formatting (`.3333333`, `3.333333E-04`, `1D+20`…),
  banker's rounding in `CINT`, integer overflow errors, 14-column print zones, "Redo from start",
  and the same `RND` sequence as QBasic for the same seed.
- **Same environment**: blue screen, menus, *Immediate* window, each SUB in its own window (F2),
  automatic code formatting when leaving a line, syntax checking, debugger (F8/F10/F9),
  F1 help and "Press any key to continue".
- **Modern editor**: Shift selection, Ctrl+C/X/V with the system clipboard, Ctrl+Z/Y,
  word movement with Ctrl+arrows, mouse, syntax highlighting and a code formatter (Edit > Format Code).

### Usage

```
qblike                    opens the IDE
qblike program.bas        opens a program in the IDE
qblike /RUN program.bas   opens and runs it
qblike /X program.bas     runs it without the IDE (like a normal executable)
qblike -w ...             starts in a window (Alt+Enter or F11 toggle fullscreen)
qblike /X program.bas a b the words after the file name are the program's COMMAND$
qblike --make-exe program.bas [output] [--fullscreen] [--target windows|linux]
                          makes a stand-alone executable (see below)
```

Files can be in CP437 (like MS-DOS files) or UTF-8 (modern editors). The encoding is detected when
opening and kept when saving. On Linux, file names used by programs (`OPEN "DATA.TXT"...`) are matched
case-insensitively, and DOS-style paths are accepted.

![QBLike](img/ide.jpg)

### Keys

| Editing | |
|---|---|
| Shift + arrows / Home / End / PgUp / PgDn | select |
| Ctrl + ← / → | previous / next word |
| Ctrl + Home / End | beginning / end |
| Ctrl+A | select all |
| Ctrl+C, Ctrl+X, Ctrl+V | copy, cut, paste; without a selection, the whole line (also Ctrl+Ins, Shift+Del, Shift+Ins) |
| Ctrl+Z, Ctrl+Y | undo, redo |
| Ctrl+Backspace, Ctrl+Del | delete word |
| Tab / Shift+Tab | indent / unindent (also blocks) |
| ← at a tab stop in the indentation | moves back a whole tab |
| Ctrl+Shift+F | format code: the selection, or the whole module/SUB/FUNCTION shown |
| Ctrl+S, Ctrl+O, Ctrl+N | save, open, new |
| Ctrl+F, Ctrl+H, F3 | find, replace, find next |
| Ctrl+G | go to line |
| Alt (press and release) or Alt+letter | menus (holding Alt shows the shortcut letters) |

| Running and debugging | |
|---|---|
| Shift+F5 | run from the start |
| F5 | continue |
| F8 / F10 | step (into / over procedures) |
| F7 | run to cursor |
| F9 | breakpoint |
| F4 | view the output screen |
| F6 | switch to/from the Immediate window |
| F2 | list of SUBs and FUNCTIONs |
| Ctrl+Break or Ctrl+Alt+Esc | stop the program at the current statement (F5 continues) |
| F1 / Shift+F1 | help on the word at the cursor / using help |

### Graphics and sound

`SCREEN 0, 1, 2, 3, 7, 8, 9, 10, 11, 12, 13` modes (3 is the PCjr/Tandy 160×200×16 mode from GW-BASIC),
with pages (`SCREEN 7,,1,0` + `PCOPY`), `PSET`, `LINE` (B/BF and style), `CIRCLE` (arcs and aspect),
`PAINT` (with tiles), `DRAW`, `GET`/`PUT`, `PALETTE`, `VIEW`, `WINDOW`, `PMAP`, `POINT`.
PC speaker sound with `BEEP`, `SOUND` and `PLAY`. In SCREEN 2, `OUT &H3D8, 26` turns on the CGA
*color burst* and shows the artifact colors of an NTSC composite monitor.

![QBLike](img/example.jpg)

### Game extensions

The full reference of all new statements and emulated hardware is in
[EXTENSIONES_en.md](EXTENSIONES_en.md). The reference of the whole language (QBasic 1.1 plus the
extensions, the same text as the editor's F1 help) is in [REFERENCE.md](REFERENCE.md).

The hardware tricks used by DOS games are emulated, and there are a few additions:

```basic
DEF SEG = &HA000: POKE y * 320& + x, c     ' direct VGA access (SCREEN 13)
WHILE (INP(&H3DA) AND 8) <> 0: WEND        ' vertical sync (70 Hz)
WHILE (INP(&H3DA) AND 8) = 0: WEND         '   (or WAIT &H3DA, 8, or NEW: WAIT VSYNC)
OUT &H3C8, 0: OUT &H3C9, r: OUT &H3C9, g: OUT &H3C9, b   ' VGA palette
k = INP(&H60)                              ' last key scan code
IF MULTIKEY(75) THEN ...                   ' NEW: key held down (several at once)
MOUSE x, y, b                              ' NEW: mouse position and buttons
MOUSE ON                                   ' NEW: shows the mouse cursor (MOUSE OFF hides it; hidden by default)
MOUSE LOCK: MOUSE dx, dy, b, w             ' NEW: pointer held for 3D games: movement and wheel
h = PERLIN(x / 64, z / 64, 0, 4)           ' NEW: Perlin noise (PERLIN SEED n), for terrain
PUT (x, y), sprite(0), MASK                ' NEW: PUT skipping color 0
CLIP 0, 20, 319, 199                       ' NEW: clipping area for PUT
FILL (x, y), c                             ' NEW: fill the area of the color at (x, y)
MUSIC "SONG.MOD", LOOP                     ' NEW: background music, MOD, MIDI or OGG (MUSIC STOP, MUSIC VOLUME v)
boom = SOUND "BOOM.WAV": SOUND PLAY boom   ' NEW: WAV sound effects, 12 channels with volume and pan
SCREEN FULL                                ' NEW: full screen (SCREEN WINDOW: back to a window)
'$INCLUDE "LIB\GFX.BI"                     ' NEW: pastes the text of another file (code libraries)
PUT buf%(0), (x, y), ship%(0), MASK        ' NEW: draw into an image buffer (SCREEN 13), then PUT it
PUT (x, y), SEG VARSEG(a%(0)), VARPTR(a%(0))  ' NEW: images by address; PEEK/POKE see the arrays
SCREEN 13, , 1, 0: PCOPY 1, 0              ' NEW: SCREEN 13 has 64 pages
PUT #1, , map%()                           ' NEW: a whole array to a BINARY file (GET reads it back)
```

In QBLike, `PUT` clips the image instead of raising an error when it goes off the screen (or the `CLIP` area).

#### Loading images

```basic
LOADBMP "back.bmp", SCREEN, 0, 0, PALETTE    ' draws at (0,0) and applies its palette
DIM ship%(130)
LOADBMP "ship.bmp", ship%(0)                 ' into the array, in GET/PUT format
PUT (x, y), ship%(0), MASK
LOADGIF "explosion.gif", anim%(0)            ' animated GIF: consecutive frames
DIM pal&(255)
LOADPAL "back.gif", pal&(0)                  ' palette only, PALETTE USING format
PALETTE USING pal&(0)
REDIM tex&(0)
LOADPNG "terrain.png", tex&(), w, h          ' any PNG as RGBA pixels (&HAABBGGRR), e.g. for GL textures
```

- Formats: indexed BMP with 2, 16 or 256 colors (uncompressed, RLE4 or RLE8, with or without palette)
  and GIF (including interlaced and animated).
- With `SCREEN`, the image must fit in the colors of the current mode (256 colors only in SCREEN 13,
  16 colors in 16-color modes, etc.); otherwise *Illegal function call*. `PALETTE` applies the file's palette.
- The array form uses the `GET`/`PUT` format of the current mode. If the array has no room,
  *Illegal function call*, like `GET`.
- Animated GIF: each frame is composed on the GIF's logical canvas and stored after the previous one.
  In SCREEN 13 with an INTEGER array, each frame takes `(4 + width * height + 1) \ 2` elements.
- `LOADPAL` needs a LONG array (like `PALETTE USING`): one element per color with the value
  `65536 * blue + 256 * green + red` (components 0-63).

`BSAVE`/`BLOAD` save and load arrays (sprites, for example) with `VARPTR(array(i))`, and emulate the
video memory of SCREEN 13, of the planar EGA/VGA modes (one file per plane, with `OUT &H3C4`/`&H3C5`)
and of the CGA and text modes.

`PEEK(&H417)` (Shift/Ctrl/Alt state) and `PEEK(&H46C)` (clock ticks) are also supported.

The AdLib / Sound Blaster FM chip is emulated on its ports (`OUT &H388`/`&H389`, `INP(&H388)` with
working timers), so FM music players written for QuickBASIC, such as Bisqwit's S3M player, run unchanged.
The `examples` folder includes `NAVES.BAS`, a complete game that uses all of this.

#### DirectQB games

`lib/directqb/DIRECTQB.BI` is a compatibility layer for DirectQB 1.61, the popular assembly game library
for QuickBASIC: every DirectQB SUB and FUNCTION rewritten in QBLike BASIC. Old DirectQB games run by
keeping their `'$INCLUDE: 'DIRECTQB.BI'` line (copy the file next to the game). See
[lib/directqb/README.md](lib/directqb/README.md). QuickBASIC programs made of several modules (a `.MAK`
file) can be joined into one file with `tools/mak2bas.py`, which keeps each module's DEFtypes, DATA and TYPEs.

#### 3D graphics (OpenGL)

QBLike draws a subset of OpenGL 1.2 in software on the `SCREEN 13` page: `glBegin`/`glEnd`, vertex arrays,
display lists, textures, lighting, fog, alpha test, blending and the depth buffer, with the C names and
the constants of `lib/gl/GL.BI` (`GL.TRIANGLES`...). Colors go to the nearest palette color, dithered.
`examples/VOXEL.BAS` is a block world in the style of the first Minecraft, `examples/GLCUBE.BAS` a spinning
cube. See [EXTENSIONES_en.md](EXTENSIONES_en.md#3d-graphics-opengl) and [lib/gl/README.md](lib/gl/README.md).

### Making executables

*File > Make EXE File* turns the program into a stand-alone executable that runs without QBLike.
It is a copy of **qbrun** (`qbrun.exe` on Windows), the QBLike run-time module, with the program
inside, like BRUN45.EXE of QuickBASIC. qbrun has the interpreter but not the editor, and by itself
it does nothing.

- You choose whether the executable starts in a **window** or **full screen**. The user can still
  pass `-w` / `--window` or `--fullscreen` to it.
- The program is saved and checked first, and it is stored obfuscated, not as readable text.
- When the program ends the executable closes. A run-time error is shown and waits for a key.
- Its command-line arguments are available in `COMMAND$`.
- Data files the program uses (images, sounds, music, data) are not included: copy them next to
  the executable.
- qbrun must be next to QBLike; without it the option explains what is missing, and the dialog only
  offers the systems whose runtime it finds. With the runtime of the other system (the package has
  `bin/windows` and `bin/linux`) you can make an executable for it too, by choosing *For: Windows /
  Linux* in the dialog or with `--target`. On Linux the executable needs SDL2, like QBLike.

```
qblike --make-exe GAME.BAS GAME.EXE --fullscreen --target windows
```

### Options

In **Options**: colors, scroll bars, tab size (4 by default), syntax highlighting, 50-line screen, CRT
effect (dos-like curvature and scanlines, or a sharp 4:3 picture), syntax checking and **speed** (maximum or roughly a 386, 486 or
Pentium, useful for old games with delay loops). Options are saved in `~/.qblike.ini` (Linux) or
`%APPDATA%\qblike.ini` (Windows).

**Edit > Format Code** (Ctrl+Shift+F) asks for confirmation and then reformats the selected lines, or the
whole module/SUB/FUNCTION shown: statements joined with `:` go on separate lines, single-line `IF`s with
several statements become block `IF`s, and blocks are re-indented by the tab size. Strings, comments, `DATA`,
labels and line numbers are kept, and Ctrl+Z undoes it:

```basic
b%=1:INPUT a%                              b% = 1
IF a%=7 THEN PRINT "HOLA": a%=9: b%=0      INPUT a%
                                    ->     IF a% = 7 THEN
                                               PRINT "HOLA"
                                               a% = 9
                                               b% = 0
                                           END IF
```

In fullscreen, the mouse pointer can't leave the picture, so it doesn't get lost in the black border.

If the window is closed with unsaved changes, a `NAME.RECOVER.BAS` copy is created.

### Building

- **Windows**: `build_windows.bat` (Visual Studio, MinGW or the TCC included with dos-like).
  Each script builds `qblike` and the run-time module `qbrun`.
- **Linux**: `sudo apt-get install libsdl2-dev libglew-dev`, then `./build_linux.sh`.
- **macOS**: `brew install sdl2 glew`, then `./build_macos.sh` (untested).

No build system is needed: it compiles with a single compiler command.

### Structure

| File | Contents |
|---|---|
| `src/lexer.c` | tokenizer |
| `src/compiler.c` | parsing and compilation to a statement tree |
| `src/interp.c` | interpreter and built-in functions |
| `src/using.c` | `PRINT USING` |
| `src/screen.c` | screen modes, graphics, keyboard, VGA port emulation |
| `src/sound.c` | `BEEP`, `SOUND`, `PLAY`, `MUSIC`, `SOUND PLAY` |
| `src/exepack.c`, `src/runtime.c` | File > Make EXE: the program appended to a copy of qbrun, and qbrun's entry point |
| `src/files.c` | files |
| `src/source.c` | loading and saving programs (module + SUBs) |
| `src/ide.c` | editor, menus, dialogs, debugger |
| `src/help.c` | built-in help |
| `src/clip.c` | system clipboard |
| `src/image.c` | BMP, GIF and PNG loading (`LOADBMP`, `LOADGIF`, `LOADPAL`, `LOADPNG`; PNG with stb_image, public domain, in `src/doslike/libs/`) |
| `src/noise.c` | Perlin noise (`PERLIN`) |
| `src/beautify.c` | code formatter (Edit > Format Code) |
| `src/sgl.c`, `src/sgl.h` | software OpenGL 1.x subset (`gl...` statements and functions) |
| `lib/directqb/` | DirectQB 1.61 compatibility library (`DIRECTQB.BI`), its documentation and tests |
| `lib/gl/` | `GL.BI` (OpenGL constants) and the software GL reference |
| `tools/mak2bas.py` | joins the modules of a QuickBASIC 4.5 multi-module program (`.MAK`) into one QBLike program: `python3 tools/mak2bas.py GAME.MAK GAMEQB.BAS` |
| `tools/help2md.py` | rebuilds `REFERENCE.md` from the built-in help: `qblike --help-dump > help.txt` then `python3 tools/help2md.py help.txt > REFERENCE.md` |
| `src/doslike/` | dos-like (with a few small changes, below) |

Changes to dos-like: `setcrtmode()` to turn the CRT effect on or off at run time, Alt+Enter for
fullscreen, mouse position also without CRT and outside the window, pointer kept inside the picture in fullscreen, on Windows preventing Alt/F10 from
activating the window's system menu (which blocked the keyboard), handling `SIGTERM`/Ctrl+C on Linux
(`SDL_QUIT`), a 64 MB stack for the program thread (deep SUB/FUNCTION recursion), and a timestamped OPL write queue (`dos_opl_write`) mixed with the rest of the audio, OPL output resampled from the chip rate (49716 Hz) to 44100 Hz and MIDI on the OPL tuned one octave down (both played too high), MOD music that can end instead of always looping, Ogg Vorbis music (`MUSIC "file.OGG"`, decoded while it plays with stb_vorbis by Sean Barrett, public domain, in `src/doslike/libs/stb_vorbis.h`), `MOUSE LOCK` (`app_pointer_capture`: SDL relative mode; on Windows the pointer is kept in the window and put back at its centre every frame) with the motion and the wheel accumulated until the program reads them, the mouse motion and wheel of the SDL backend fixed (the motion was stored in the wrong fields and the wheel divided by 120), and without the built-in AWE32 SoundFont (1 MB that QBLike doesn't use: MIDI is played on the OPL). It is compiled with `DISABLE_SCREEN_FRAME` (no monitor frame) and `DISABLE_SYSTEM_CURSOR`
(QBLike draws its own mouse cursor, like the DOS driver: an arrow in graphics modes, an inverted block in
text mode).

### Memory limits

QBasic ran in real-mode DOS, with 64 KB per array, about 60 KB for all strings together and a few
hundred levels of SUB/FUNCTION recursion. QBLike has none of those limits:

| | QBasic 1.1 | QBLike |
|---|---|---|
| Array size | 64 KB | up to 64 million elements per array, as far as memory goes |
| Array subscripts | -32768 to 32767 | the whole LONG range |
| String length | 32767 characters | 1 GB |
| Memory for all strings | ~60 KB | all available memory |
| SUB/FUNCTION recursion | a few hundred levels | about 100000 levels (then *Out of stack space*) |
| Program size | ~64 KB of code per module | no limit |
| Open files | 15 | 255 |

`LEN` and `INSTR` return LONG, so they work with long strings. `FRE("")` and `FRE(-1)` return
268435456 (256 MB) and `FRE(-2)` 67108864, so programs that check the free memory before starting
find plenty. Numeric arrays take QBasic's bytes per element (INTEGER 2, LONG and SINGLE 4, DOUBLE 8),
so a 10-million-element INTEGER array needs 20 MB; elements of string and `TYPE` arrays take 40 bytes
plus their contents. When memory runs out the program gets *Out of memory* (error 7), which `ON ERROR`
can catch. Fixed-length strings (`STRING * n`) and `RANDOM` records keep QBasic's limit of
32767 bytes, so the files stay compatible.

### Known limitations

- The interface and messages are in English, like the original QBasic.
- Not implemented: `CHAIN`, `CALL ABSOLUTE`/`INTERRUPT`, `ON COM`/`ON PEN`/`ON STRIG`,
  `ON KEY` (accepted but never fires), the split view (*View > Split*) and printing. `LPRINT` output is discarded.
- `PEEK`/`POKE` only work on video memory and the BIOS areas listed. `VARPTR` and `VARSEG` return 0,
  except in the `BLOAD`/`BSAVE file$, VARPTR(array(i))` form; `VARPTR$` works inside `PLAY` and `DRAW`.
- The mouse wheel is not available (dos-like does not expose it).

### License

dos-like is by Mattias Gustavsson (MIT or public domain, your choice).
QBLike is MIT licensed.

---

## Español

Un entorno de programación compatible con **QBasic 1.1** para Windows y Linux nativos,
construido sobre [dos-like](https://github.com/mattiasgustavsson/dos-like) de Mattias Gustavsson.

![QBLike](img/welcome.jpg)

Es una reimplementación desde cero (*clean-room*): no contiene código de Microsoft. Se ha escrito a partir
de la documentación del lenguaje y del comportamiento observable de QBasic.

- **Mismo lenguaje**: tipos `%` `&` `!` `#` `$`, `TYPE`, `SUB`/`FUNCTION` con paso por referencia,
  `DEF FN`, `GOSUB`, `ON ERROR`, `SELECT CASE`, `DATA`, archivos secuenciales, aleatorios y binarios,
  `PRINT USING`, etc.
- **Mismo comportamiento**: formato numérico de `PRINT`/`STR$` (`.3333333`, `3.333333E-04`,
  `1D+20`…), redondeo bancario de `CINT`, errores de desbordamiento de enteros, zonas de 14 columnas,
  "Redo from start", y la misma secuencia de `RND` que QBasic para la misma semilla.
- **Mismo entorno**: pantalla azul, menús, ventana *Immediate*, cada SUB en su propia ventana (F2),
  formato automático del código al cambiar de línea, comprobación de sintaxis, depurador (F8/F10/F9),
  ayuda con F1 y "Press any key to continue".
- **Editor moderno**: selección con Shift, Ctrl+C/X/V con el portapapeles del sistema, Ctrl+Z/Y,
  movimiento por palabras con Ctrl+flechas, ratón, resaltado de sintaxis y formateador de código (Edit > Format Code).

### Uso

```
qblike                    abre el IDE
qblike programa.bas       abre un programa en el IDE
qblike /RUN programa.bas  lo abre y lo ejecuta
qblike /X programa.bas    lo ejecuta sin IDE (como un ejecutable normal)
qblike -w ...             arranca en ventana (Alt+Intro o F11 alternan pantalla completa)
qblike /X programa.bas a b las palabras tras el nombre del archivo son el COMMAND$ del programa
qblike --make-exe programa.bas [salida] [--fullscreen] [--target windows|linux]
                          crea un ejecutable independiente (ver más abajo)
```

Los archivos pueden estar en CP437 (como los de MS-DOS) o en UTF-8 (editores modernos). La codificación se
detecta al abrir y se conserva al guardar. En Linux, los nombres de archivo de los programas
(`OPEN "DATOS.TXT"...`) se buscan sin distinguir mayúsculas y minúsculas, y se aceptan rutas estilo DOS.

![QBLike](img/ide.jpg)

### Teclas

| Edición | |
|---|---|
| Shift + flechas / Inicio / Fin / RePág / AvPág | seleccionar |
| Ctrl + ← / → | palabra anterior / siguiente |
| Ctrl + Inicio / Fin | principio / final |
| Ctrl+A | seleccionar todo |
| Ctrl+C, Ctrl+X, Ctrl+V | copiar, cortar, pegar; sin selección, la línea entera (también Ctrl+Ins, Shift+Supr, Shift+Ins) |
| Ctrl+Z, Ctrl+Y | deshacer, rehacer |
| Ctrl+Retroceso, Ctrl+Supr | borrar palabra |
| Tab / Shift+Tab | indentar / desindentar (también bloques) |
| ← en una tabulación de la sangría | retrocede la tabulación entera |
| Ctrl+Shift+F | formatear código: la selección, o el módulo/SUB/FUNCTION visible entero |
| Ctrl+S, Ctrl+O, Ctrl+N | guardar, abrir, nuevo |
| Ctrl+F, Ctrl+H, F3 | buscar, reemplazar, buscar siguiente |
| Ctrl+G | ir a línea |
| Alt (pulsar y soltar) o Alt+letra | menús (mantener Alt muestra las letras de acceso) |

| Ejecución y depuración | |
|---|---|
| Shift+F5 | ejecutar desde el principio |
| F5 | continuar |
| F8 / F10 | paso a paso (entrando / sin entrar en procedimientos) |
| F7 | ejecutar hasta el cursor |
| F9 | punto de interrupción |
| F4 | ver la pantalla de salida |
| F6 | cambiar a/desde la ventana Immediate |
| F2 | lista de SUBs y FUNCTIONs |
| Ctrl+Pausa o Ctrl+Alt+Esc | detener el programa en la instrucción actual (F5 continúa) |
| F1 / Shift+F1 | ayuda sobre la palabra del cursor / uso de la ayuda |

### Gráficos y sonido

Modos `SCREEN 0, 1, 2, 3, 7, 8, 9, 10, 11, 12, 13` (el 3 es el 160×200×16 de PCjr/Tandy, de GW-BASIC), con páginas (`SCREEN 7,,1,0` + `PCOPY`), `PSET`,
`LINE` (B/BF y estilo), `CIRCLE` (arcos y aspecto), `PAINT` (con mosaicos), `DRAW`, `GET`/`PUT`,
`PALETTE`, `VIEW`, `WINDOW`, `PMAP`, `POINT`. Sonido de altavoz de PC con `BEEP`, `SOUND` y `PLAY`.
En SCREEN 2, `OUT &H3D8, 26` activa el *color burst* de la CGA y se ven los colores por artefacto de un
monitor compuesto NTSC.

![QBLike](img/example.jpg)

### Extensiones para juegos

La referencia completa de todas las instrucciones nuevas y del hardware emulado está en
[EXTENSIONES_es.md](EXTENSIONES_es.md). La referencia de todo el lenguaje (QBasic 1.1 más las
extensiones, el mismo texto que la ayuda F1 del editor, en inglés) está en [REFERENCE.md](REFERENCE.md).

Se emulan los trucos de hardware que usaban los juegos de DOS, y hay dos añadidos:

```basic
DEF SEG = &HA000: POKE y * 320& + x, c     ' acceso directo a la VGA (SCREEN 13)
WHILE (INP(&H3DA) AND 8) <> 0: WEND        ' sincronización vertical (70 Hz)
WHILE (INP(&H3DA) AND 8) = 0: WEND         '   (o WAIT &H3DA, 8, o NUEVO: WAIT VSYNC)
OUT &H3C8, 0: OUT &H3C9, r: OUT &H3C9, g: OUT &H3C9, b   ' paleta VGA
k = INP(&H60)                              ' último código de tecla
IF MULTIKEY(75) THEN ...                   ' NUEVO: tecla pulsada (varias a la vez)
MOUSE x, y, b                              ' NUEVO: posición del ratón y botones
MOUSE ON                                   ' NUEVO: muestra el cursor del ratón (MOUSE OFF lo oculta; oculto por defecto)
MOUSE LOCK: MOUSE dx, dy, b, w             ' NUEVO: puntero retenido para juegos 3D: movimiento y rueda
h = PERLIN(x / 64, z / 64, 0, 4)           ' NUEVO: ruido de Perlin (PERLIN SEED n), para terrenos
PUT (x, y), sprite(0), MASK                ' NUEVO: PUT saltándose el color 0
CLIP 0, 20, 319, 199                       ' NUEVO: área de recorte para PUT
FILL (x, y), c                             ' NUEVO: rellena la zona del color que hay en (x, y)
MUSIC "TEMA.MOD", LOOP                     ' NUEVO: música de fondo, MOD, MIDI u OGG (MUSIC STOP, MUSIC VOLUME v)
boom = SOUND "BOOM.WAV": SOUND PLAY boom   ' NUEVO: efectos de sonido WAV, 12 canales con volumen y pan
SCREEN FULL                                ' NUEVO: pantalla completa (SCREEN WINDOW: de vuelta a ventana)
'$INCLUDE "LIB\GFX.BI"                     ' NUEVO: pega el texto de otro archivo (bibliotecas de código)
PUT buf%(0), (x, y), nave%(0), MASK        ' NUEVO: dibuja en un búfer de imagen (SCREEN 13) y luego PUT
PUT (x, y), SEG VARSEG(a%(0)), VARPTR(a%(0))  ' NUEVO: imágenes por dirección; PEEK/POKE ven los arrays
SCREEN 13, , 1, 0: PCOPY 1, 0              ' NUEVO: SCREEN 13 tiene 64 páginas
PUT #1, , mapa%()                          ' NUEVO: un array entero a un archivo BINARY (GET lo lee)
```

En QBLike, `PUT` recorta la imagen en lugar de dar error cuando se sale de la pantalla (o del área de `CLIP`).

#### Cargar imágenes

```basic
LOADBMP "fondo.bmp", SCREEN, 0, 0, PALETTE   ' dibuja en (0,0) y aplica su paleta
DIM nave%(130)
LOADBMP "nave.bmp", nave%(0)                 ' al array, en formato GET/PUT
PUT (x, y), nave%(0), MASK
LOADGIF "explosion.gif", anim%(0)            ' GIF animado: fotogramas consecutivos
DIM pal&(255)
LOADPAL "fondo.gif", pal&(0)                 ' solo la paleta, formato PALETTE USING
PALETTE USING pal&(0)
REDIM tex&(0)
LOADPNG "terreno.png", tex&(), w, h          ' cualquier PNG como píxeles RGBA (&HAABBGGRR), p. ej. para texturas GL
```

- Formatos: BMP indexado de 2, 16 o 256 colores (sin comprimir, RLE4 o RLE8, con o sin paleta) y GIF
  (incluido entrelazado y animado).
- Con `SCREEN`, la imagen debe caber en los colores del modo actual (256 colores solo en SCREEN 13,
  16 colores en modos de 16, etc.); si no, da *Illegal function call*. `PALETTE` aplica la paleta del archivo.
- En la forma de array se usa el formato de `GET`/`PUT` del modo actual. Si el array no tiene espacio,
  da *Illegal function call*, igual que `GET`.
- GIF animado: cada fotograma se compone sobre el lienzo lógico del GIF y se guarda tras el anterior.
  En SCREEN 13 con array INTEGER, cada fotograma ocupa `(4 + ancho * alto + 1) \ 2` elementos.
- `LOADPAL` necesita un array LONG (como `PALETTE USING`): un elemento por color con el valor
  `65536 * azul + 256 * verde + rojo` (componentes 0-63).

`BSAVE`/`BLOAD` guardan y cargan arrays (por ejemplo, sprites) con `VARPTR(array(i))`, y emulan la
memoria de vídeo de SCREEN 13, de los modos EGA/VGA planares (un archivo por plano, con
`OUT &H3C4`/`&H3C5`) y de los modos CGA y de texto.

También se admiten `PEEK(&H417)` (estado de Mayús/Ctrl/Alt) y `PEEK(&H46C)` (ticks del reloj).

El chip FM de AdLib / Sound Blaster está emulado en sus puertos (`OUT &H388`/`&H389`, `INP(&H388)` con
temporizadores), así que los reproductores de música FM escritos para QuickBASIC, como el reproductor de
S3M de Bisqwit, funcionan sin cambios.
La carpeta `examples` incluye `NAVES.BAS`, un juego completo que usa todo esto.

#### Juegos de DirectQB

`lib/directqb/DIRECTQB.BI` es una capa de compatibilidad con DirectQB 1.61, la popular librería en
ensamblador para juegos en QuickBASIC: todos los SUB y FUNCTION de DirectQB reescritos en BASIC de QBLike.
Los juegos de DirectQB funcionan conservando su línea `'$INCLUDE: 'DIRECTQB.BI'` (basta copiar el archivo
junto al juego). Ver [lib/directqb/README_es.md](lib/directqb/README_es.md). Los programas de QuickBASIC hechos de varios módulos
(un archivo `.MAK`) se pueden unir en un solo archivo con `tools/mak2bas.py`, que conserva los DEFtype, DATA y TYPE de cada módulo.

#### Gráficos 3D (OpenGL)

QBLike dibuja un subconjunto de OpenGL 1.2 por software sobre la página de `SCREEN 13`: `glBegin`/`glEnd`,
arrays de vértices, listas de visualización, texturas, iluminación, niebla, *alpha test*, transparencia y
buffer de profundidad, con los nombres de C y las constantes de `lib/gl/GL.BI` (`GL.TRIANGLES`...). Los
colores van al color de la paleta más cercano, con tramado. `examples/VOXEL.BAS` es un mundo de bloques al
estilo del primer Minecraft, `examples/GLCUBE.BAS` un cubo que gira. Ver
[EXTENSIONES_es.md](EXTENSIONES_es.md#gráficos-3d-opengl) y [lib/gl/README_es.md](lib/gl/README_es.md).

### Crear ejecutables

*File > Make EXE File* convierte el programa en un ejecutable independiente que funciona sin QBLike.
Es una copia de **qbrun** (`qbrun.exe` en Windows), el módulo de ejecución de QBLike, con el programa
dentro, como el BRUN45.EXE de QuickBASIC. qbrun tiene el intérprete pero no el editor, y por sí solo
no hace nada.

- Se elige si el ejecutable arranca **en ventana** o **a pantalla completa**. El usuario aún puede
  pasarle `-w` / `--window` o `--fullscreen`.
- El programa se guarda y se comprueba antes, y se almacena ofuscado, no como texto legible.
- Cuando el programa termina, el ejecutable se cierra. Un error en tiempo de ejecución se muestra y
  espera una tecla.
- Sus argumentos de la línea de órdenes están en `COMMAND$`.
- Los archivos de datos que use el programa (imágenes, sonidos, música, datos) no se incluyen: hay
  que copiarlos junto al ejecutable.
- qbrun debe estar junto a QBLike; si no está, la opción explica lo que falta, y el diálogo solo
  ofrece los sistemas cuyo runtime encuentra. Con el runtime del otro sistema (el paquete trae `bin/windows` y
  `bin/linux`) también se puede crear un ejecutable para él, eligiendo *For: Windows / Linux* en el
  diálogo o con `--target`. En Linux el ejecutable necesita SDL2, como QBLike.

```
qblike --make-exe JUEGO.BAS JUEGO.EXE --fullscreen --target windows
```

### Opciones

En **Options**: colores, barras de desplazamiento, tamaño del tabulador (4 por defecto), resaltado de sintaxis,
pantalla de 50 líneas, efecto CRT (curvatura y líneas de barrido de dos-like, o imagen nítida en proporción 4:3),
comprobación de sintaxis y
**velocidad** (máxima o aproximada a un 386, 486 o Pentium, útil para juegos antiguos con bucles de espera).
Las opciones se guardan en `~/.qblike.ini` (Linux) o `%APPDATA%\qblike.ini` (Windows).

**Edit > Format Code** (Ctrl+Shift+F) pide confirmación y reformatea las líneas seleccionadas, o el módulo/SUB/FUNCTION
visible entero: las instrucciones unidas con `:` pasan a líneas separadas, los `IF` de una línea con varias
instrucciones se convierten en `IF` de bloque, y los bloques se reindentan con el tamaño del tabulador. Se
conservan cadenas, comentarios, `DATA`, etiquetas y números de línea, y Ctrl+Z lo deshace:

```basic
b%=1:INPUT a%                              b% = 1
IF a%=7 THEN PRINT "HOLA": a%=9: b%=0      INPUT a%
                                    ->     IF a% = 7 THEN
                                               PRINT "HOLA"
                                               a% = 9
                                               b% = 0
                                           END IF
```

En pantalla completa, el puntero del ratón no puede salir de la imagen, para que no se pierda en el borde negro.

Si se cierra la ventana con cambios sin guardar, se crea una copia `NOMBRE.RECOVER.BAS`.

### Compilar

- **Windows**: `build_windows.bat` (Visual Studio, MinGW o el TCC incluido con dos-like).
  Cada script compila `qblike` y el módulo de ejecución `qbrun`.
- **Linux**: `sudo apt-get install libsdl2-dev libglew-dev` y después `./build_linux.sh`.
- **macOS**: `brew install sdl2 glew` y después `./build_macos.sh` (sin probar).

No hace falta ningún sistema de construcción: se compila con una sola orden del compilador.

### Estructura

| Archivo | Contenido |
|---|---|
| `src/lexer.c` | tokenizador |
| `src/compiler.c` | análisis y compilación a árbol de sentencias |
| `src/interp.c` | intérprete y funciones integradas |
| `src/using.c` | `PRINT USING` |
| `src/screen.c` | modos de pantalla, gráficos, teclado, emulación de puertos VGA |
| `src/sound.c` | `BEEP`, `SOUND`, `PLAY`, `MUSIC`, `SOUND PLAY` |
| `src/exepack.c`, `src/runtime.c` | File > Make EXE: el programa añadido a una copia de qbrun, y el punto de entrada de qbrun |
| `src/files.c` | archivos |
| `src/source.c` | carga y guardado de programas (módulo + SUBs) |
| `src/ide.c` | editor, menús, diálogos, depurador |
| `src/help.c` | ayuda integrada |
| `src/clip.c` | portapapeles del sistema |
| `src/image.c` | carga de BMP, GIF y PNG (`LOADBMP`, `LOADGIF`, `LOADPAL`, `LOADPNG`; PNG con stb_image, de dominio público, en `src/doslike/libs/`) |
| `src/noise.c` | ruido de Perlin (`PERLIN`) |
| `src/beautify.c` | formateador de código (Edit > Format Code) |
| `src/sgl.c`, `src/sgl.h` | subconjunto de OpenGL 1.x por software (instrucciones y funciones `gl...`) |
| `lib/directqb/` | librería de compatibilidad con DirectQB 1.61 (`DIRECTQB.BI`), su documentación y sus pruebas |
| `lib/gl/` | `GL.BI` (constantes de OpenGL) y la referencia del GL por software |
| `tools/mak2bas.py` | une los módulos de un programa multimódulo de QuickBASIC 4.5 (`.MAK`) en un solo programa de QBLike: `python3 tools/mak2bas.py JUEGO.MAK JUEGOQB.BAS` |
| `tools/help2md.py` | regenera `REFERENCE.md` a partir de la ayuda integrada: `qblike --help-dump > help.txt` y luego `python3 tools/help2md.py help.txt > REFERENCE.md` |
| `src/doslike/` | dos-like (con dos pequeños cambios, abajo) |

Cambios en dos-like: `setcrtmode()` para activar o desactivar el efecto CRT en tiempo de ejecución,
Alt+Intro para pantalla completa, posición del ratón también sin CRT y fuera de la ventana, puntero confinado a la imagen en pantalla completa, en Windows impedir que Alt/F10 activen el menú de sistema de la ventana
(que bloqueaba el teclado), atender el cierre por `SIGTERM`/Ctrl+C en Linux (`SDL_QUIT`) una pila de 64 MB para el hilo del programa (recursión profunda de SUB/FUNCTION) y una cola de escrituras al OPL con marca de tiempo (`dos_opl_write`) que se mezcla con el resto del audio, la salida del OPL remuestreada de la frecuencia del chip (49716 Hz) a 44100 Hz y el MIDI por OPL bajado una octava (ambos sonaban más agudos), música MOD que puede terminar en vez de repetirse siempre, música Ogg Vorbis (`MUSIC "archivo.OGG"`, descodificada mientras suena con stb_vorbis de Sean Barrett, de dominio público, en `src/doslike/libs/stb_vorbis.h`), `MOUSE LOCK` (`app_pointer_capture`: modo relativo de SDL; en Windows el puntero se mantiene en la ventana y vuelve a su centro en cada fotograma) con el movimiento y la rueda acumulados hasta que el programa los lee, el movimiento del ratón y la rueda del backend de SDL corregidos (el movimiento se guardaba en los campos equivocados y la rueda se dividía entre 120), y sin el SoundFont AWE32 integrado (1 MB que QBLike no usa: el MIDI se toca con el OPL). Se compila con `DISABLE_SCREEN_FRAME`
(sin el marco del monitor) y `DISABLE_SYSTEM_CURSOR` (QBLike dibuja su propio cursor de ratón, como el
controlador de DOS: flecha en modos gráficos, bloque invertido en modo texto).

### Límites de memoria

QBasic funcionaba en el modo real de DOS, con 64 KB por array, unos 60 KB para todas las cadenas
juntas y unos cientos de niveles de recursión de SUB/FUNCTION. QBLike no tiene ninguno de esos límites:

| | QBasic 1.1 | QBLike |
|---|---|---|
| Tamaño de un array | 64 KB | hasta 64 millones de elementos por array, hasta donde llegue la memoria |
| Índices de array | -32768 a 32767 | todo el rango LONG |
| Longitud de una cadena | 32767 caracteres | 1 GB |
| Memoria para todas las cadenas | ~60 KB | toda la memoria disponible |
| Recursión de SUB/FUNCTION | unos cientos de niveles | unos 100000 niveles (después, *Out of stack space*) |
| Tamaño del programa | ~64 KB de código por módulo | sin límite |
| Archivos abiertos | 15 | 255 |

`LEN` e `INSTR` devuelven LONG, así que funcionan con cadenas largas. `FRE("")` y `FRE(-1)`
devuelven 268435456 (256 MB) y `FRE(-2)` 67108864, de modo que los programas que comprueban la memoria
libre antes de empezar encuentran de sobra. Los arrays de números ocupan los bytes de QBasic por elemento
(INTEGER 2, LONG y SINGLE 4, DOUBLE 8), así que un array INTEGER de 10 millones de elementos necesita 20 MB;
los elementos de arrays de cadenas y de `TYPE` ocupan 40 bytes más su contenido. Si se acaba la memoria, el programa recibe
*Out of memory* (error 7), que `ON ERROR` puede atrapar. Las cadenas de longitud fija (`STRING * n`) y los
registros `RANDOM` mantienen el límite de 32767 bytes de QBasic, para que los archivos sigan siendo compatibles.

### Limitaciones conocidas

- La interfaz y los mensajes están en inglés, como el QBasic original.
- No implementados: `CHAIN`, `CALL ABSOLUTE`/`INTERRUPT`, `ON COM`/`ON PEN`/`ON STRIG`,
  `ON KEY` (se acepta pero no se dispara), la vista dividida (*View > Split*) y la impresión. `LPRINT` se descarta.
- `PEEK`/`POKE` solo funcionan sobre la memoria de vídeo y las zonas de la BIOS indicadas. `VARPTR` y
  `VARSEG` devuelven 0, salvo en la forma `BLOAD`/`BSAVE archivo$, VARPTR(array(i))`; `VARPTR$` funciona
  dentro de `PLAY` y `DRAW`.
- La rueda del ratón no está disponible (dos-like no la expone).

### Licencia

dos-like es de Mattias Gustavsson (MIT o dominio público, a elegir).
QBLike tiene licencia MIT.
