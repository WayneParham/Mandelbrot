About
-----
This is the source of the CSA Mandelbrot Rendering tool, created by Computer System Architects (CSA) around 1989.

It maps an existing Transputer network and loads workers onto every T4xx/T8xx found.

Integer as well as floating point workers are provided.
Graphical output is Hercules, CGA, EGA, or VGA (16 colors max).


Prerequisites
-------------
* A x86 PC running MS-DOS
* At least one Transputer node using a B004 interface
* Borland C-compiler (use this [link to download Borland CPP 3.1](https://archive.org/details/bcpp31))
* Logical Systems C-compiler (use this [link to download Transputer archives, containing LSC](https://ParhamData.com/Transputer/Transputer_Archive.zip))


Build
-------------
1. Edit the toolchain path macros near the top of `MAKEFILE` (`BCLIB`, `BCINC`, `BCBIN`, `LSCBIN`, `LSCINC`) to match your Borland C++ and Logical Systems C (1989) directories. Keep paths short to stay under the MS-DOS 126-character command-line limit.
2. Ensure your Logical Systems C environment is configured so the Transputer linker (`vtlnk`) can locate `t8lib.tll`.
3. From this directory in MS-DOS or DOSBox, run the bundled `lscmake` utility (rather than Borland's `make`):

       lscmake

   This builds the Transputer bootstrap and worker payloads into `.arr` C arrays, assembles `LKIO.ASM` and `SCREEN2.ASM`, compiles and links `MAN.EXE`, and removes intermediate build files.


Usage
-------------
Type `man ?` at the DOS prompt for a quick summary of command-line options:

    man [-b #] [-i #] [-a[#]cd#ehptv]

### Command-Line Options
* `-v` — VGA graphics (`640x480`, 16 colors)
* `-e` — EGA graphics (`640x350`, 16 colors)
* `-c` — CGA graphics (`320x200`, 4 colors)
* `-h` — Hercules monochrome graphics (`720x348`, dithered)
  *(If no video flag is given, `man` prompts you to choose a graphics mode at startup.)*
* `-b #` — B004-compatible link adaptor base I/O address (default `0x150`)
* `-d#` — DMA channel (`1`–`3`)
* `-p` — Enable DMA link transfers using default channel `1`
* `-t` — Host-only mode (renders on the PC CPU without a Transputer network)
* `-i #` — Fixed maximum iteration count (default scales automatically from `150` to `1024` with zoom depth)
* `-a[#]` — Auto-zoom slideshow mode: continuously plays back saved coordinates from `man.dat` with an optional `#`-second pause (`0`–`9`, default `3`) between frames until a key is pressed

### Interactive Operation
On startup (without `-a`), `man` initializes and maps the Transputer network (unless `-t` is used), loading floating-point workers for `T8xx` networks, fixed-point workers for `T4xx` networks, or a compact 2 KB overlay worker if any node only has 2 KB of on-chip RAM.

It then shows the command summary and waits at `-- Press a key to continue --`. Pressing an ordinary key (such as `Space` or `Enter`) renders the initial outermost frame; pressing any of the command keys below immediately records and acts on that command once the initial frame finishes (or exits immediately for `End` / `Ctrl-C`):

* **`Home`** — Open the interactive zoom box on the current image:
  * **Arrow keys** — Move the zoom box (or resize it after pressing `Ins`); holding a key accelerates movement
  * **`Ins`** — Toggle between moving and resizing the zoom box
  * **`Home`** — Zoom into the selected box and render
  * **`Esc`** — Cancel the zoom box
* **`A`** — Start **Auto-Explore** mode: automatically selects a random zoom box containing fractal detail (avoiding all-black regions), outlines it on the current screen while rendering the new zoomed image into an off-screen frame buffer, swaps the completed image onto the display, and repeats continuously. Press **`Esc`** at any time to stop Auto-Explore and return to manual controls.
* **`PgUp`** — Reset back to the outermost initial Mandelbrot frame and re-render.
* **`PgDn`** — Save the current view's coordinates, range, and iteration count to `man.dat` (for playback with `man -a`).
* **`End`** or **`Ctrl-C`** — Exit cleanly to MS-DOS, restoring text mode and shutting down link/DMA state (`Ctrl-C` works at any prompt or mid-render).

### Automatic Reset
Subsequent frames render into an off-screen frame buffer so the last completed image remains visible until the new frame is ready to swap onto the display. If zooming exceeds the numerical precision of the active math engine (64-bit floating-point on `T8xx`/Host, or 32-bit fixed-point on `T4xx`), or if Auto-Explore finds no region on the current screen within the `20%`–`70%` Mandelbrot-set membership window, the view automatically resets to the outermost initial frame and renders again from the top.
