About
-----
This is the source of the CSA Mandelbrot Rendering tool, created by Computer System Architects (CSA) around 1989.

It maps an existing Transputer network and loads workers onto every T4xx/T8xx found.

Integer as well as floating point workers are provided.

Graphical output is Hercules, CGA, EGA, VGA, SVGA or RGB TrueColor. By default, the program automatically detects and sizes the display to the best resolution and color depth supported by the hardware.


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

    man [-b #] [-i #] [-s #] [-a[#]d#mpt]

### Command-Line Options
* *(default, no `-m`)* — Automatically detects and selects the best available video mode (VESA SVGA 256-color or 15/16/24/32-bit RGB HiColor/TrueColor up to the display's maximum supported resolution using `HIMEM.SYS` XMS extended memory for the off-screen frame buffer, falling back automatically to VGA, EGA, CGA, or Hercules when VESA SVGA is unavailable)
* `-m` — Prompt at startup to choose from all available video modes (with Auto-detect best mode listed first, followed by Hercules, CGA, EGA, VGA, and all detected VESA SVGA / RGB TrueColor modes)
* `-b #` — B004-compatible link adaptor base I/O address (default `0x150`)
* `-d#` — DMA channel (`1`–`3`)
* `-p` — Enable DMA link transfers using default channel `1`
* `-s #` — Built-in screen blanker timeout in minutes (default `5`; `-s 0` disables the screen blanker)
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

### Built-In Screen Blanker & Automatic Wake/Redraw
If no key is pressed and the mouse is not moved for 5 minutes (`BLANK_MINS = 5`, configurable via `-s #` or disabled with `-s 0`), `man` automatically parks the display in a blanked `80x25` text mode (cursor hidden, pure black screen)—even during long deep-zoom or Auto-Explore renders—while continuing off-screen rendering in the background. When enabled inside a Windows 95 (or Windows 3.1) DOS session, `man` also inspects Windows' configured screen-saver timeout at startup and automatically shortens its blanking interval to 15 seconds below Windows' timeout whenever an active Windows screen saver is set at or below `man`'s blanker timeout, ensuring `man` always leaves VESA SVGA mode and parks in standard text mode before Windows' screen saver engages. The screen stays blanked across subsequent Auto-Explore frame completions until you **move the mouse, click a mouse button, or press any key**, which re-enters the active graphics mode and immediately repaints the latest completed image from the frame buffer (without triggering a menu command or interrupting an active render). Clicking the mouse or pressing `Space` or `Enter` at the prompt likewise refreshes the display from the frame buffer.

### Automatic Reset
Subsequent frames render into an off-screen frame buffer so the last completed image remains visible until the new frame is ready to swap onto the display. If zooming exceeds the numerical precision of the active math engine (64-bit floating-point on `T8xx`/Host, or 32-bit fixed-point on `T4xx`), or if Auto-Explore finds no region on the current screen within the `20%`–`70%` Mandelbrot-set membership window, the view automatically resets to the outermost initial frame and renders again from the top.

### Running Under Windows 95
When running `man.exe` inside a Windows 95 DOS session (rather than pure MS-DOS mode):
* Run in **full-screen** DOS (`Alt+Enter`), as Windows 95 blocks VESA SVGA graphics modes in a windowed DOS box.
* Because `man.exe` automatically detects Windows' active screen-saver timeout and parks in standard `80x25` text mode before a Windows GUI screen saver takes over the display, `man.exe` recovers cleanly when returning from a Windows screen saver or monitor standby (the first key press or mouse movement wakes Windows / monitor power, and the next key press or mouse movement restores the Mandelbrot display). If you prefer `man.exe`'s built-in screen blanker to handle screen blanking exclusively without launching Windows' own screen saver afterward, right-click your **MS-DOS Prompt** shortcut (or `MAN.EXE`) → **Properties** → **Misc** tab and uncheck **`Allow screen saver`** under *Foreground*.
