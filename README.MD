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
Type "man ?" for options. 
