# Running the game on a modern system (SDL3)

The SDL3 program runs the game - the title and character creation (CODE.1) and the game (CODE.2) - as one native
program on Linux, from your own copy of the game's files. Nothing of the game is in this repository.

## What you need

- the installed game directory of the DOS release (the files `RES0` .. `RES8`, `LEVELS.DAT`, `INFO.DAT`, `SAMPLE.AD`,
  `A32*.DLL`, `SAVE00` ...), writable: the game writes its saves, `WORK` and `AUTOMAPS` there, as under DOS;
- the CD's files (a mounted CD or ISO image, or a copy of its files): the speech and the CD check read them;
- to build: gcc and g++ with 32-bit support (`gcc -m32`), SDL 3 with its 32-bit library (`pkg-config sdl3`; on
  Arch-based systems the 64-bit package plus `lib32-sdl3`), python3, and the repository's DOS build set up as
  README.md describes (`make reference`, `make IMPL=c`): the program is built from the same objects as the host build
  and takes the assembler modules' data from the reference image.

## Build

    make SDL=1            # build/sdl-direct/ravenloft
    make sdl-test         # its tests (the end-to-end part needs GAMEDIR / GAMEISO as the other tests)

The default is the direct backend (src/platform/native): the platform interface written on SDL's events, no DOS backend
and no model of the PC.  Other builds of the same program:

    make SDL=1 BACKEND=machine       # build/sdl/ravenloft: the DOS backend on a model of the PC (src/platform/sdl/machine.c)
    make sdl-test BACKEND=machine    # (--irq sync or signal)
    make SDL=1 HOSTCC=clang          # build/sdl-direct-clang/ravenloft (make sdl-test HOSTCC=clang)
    make SDL=1 SAN=1                 # build/sdl-san-direct/ravenloft: with AddressSanitizer / UBSan (make sdl-test SAN=1)
    make SDL=1 BITS=64               # build/sdl-direct-64/ravenloft: a 64-bit program (HOSTCC=clang too; make sdl-test BITS=64);
                                     # needs the 64-bit SDL3 only - the game keeps its 32-bit data model (docs/refactor/bits64-inventory.md)

## Start

    build/sdl-direct/ravenloft --game /path/to/game --cd /path/to/cd

or with `RAVENLOFT_GAME` and `RAVENLOFT_CD` in the environment. The CD's directory is mounted at the drive letter that
the game's `INFO.DAT` names (the installer wrote it there).

Options:

| option | |
|---|---|
| `--scale N` | window size N x 640 x 400 (default 2); the window can be resized, the picture keeps integer steps |
| `--aspect 4:3` | the picture as a VGA monitor showed it (4:3) instead of square pixels |
| `--fullscreen` | full screen |
| `--opl2` | music on an OPL2 (Ad Lib / Sound Blaster) instead of the OPL3 of the Sound Blaster Pro 2 |
| `--no-sound` | no sound device (as "none" in the DOS set-up) |
| `--sound-cfg` | the sound configuration of the game's own `SOUND.CFG` instead of this program's (FM music, Sound Blaster digital effects); music devices other than FM play as FM |
| `--irq sync` / `--irq signal` | how the timer, keyboard and mouse interrupts reach the game: at the game's next call into the platform (`sync`, the default and the only mode of the direct backend; on the machine build a signal only as a safety net for an interrupt that waited 20 ms) or, on the machine build (`BACKEND=machine`), by a POSIX signal that interrupts it wherever it is (`signal`, Linux); also `RAVENLOFT_IRQ` |

## What it does

- The launcher `R.EXE` is built in: the game starts with CODE.2 (the title menu); "create characters" runs character
  creation, which returns to the game; quitting deletes `CHARS` as `R.EXE` does.  As `R.EXE`, it empties the game
  directory's `WORK` at the start, after every run of the game program and at the end: the game keeps the levels the
  party has visited there, and a new game would otherwise start in the levels a former session left (a killed monster
  stays dead).
- Keyboard and mouse reach the game as the PC's keyboard controller and mouse driver delivered them (scan codes, the
  mouse driver's events and counters); the timer runs at the PC's 18.2 Hz.  The direct backend delivers them when the
  game next calls into the platform (a tick read, a key or mouse poll, the end of a held section).
- Closing the window asks the game to quit (Alt+Q); closing it a second time ends the program at once.
- Music (XMIDI on an emulated OPL chip, ymfm) and the digital effects (VOC) are played by the program's own audio
  engine in place of the AIL drivers (the game's sound interface include/pf_audio.h; `RAVENLOFT_AIL_TRACE=1` prints
  each of its calls on stderr).

## Without a display

    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/sdl-direct/ravenloft --game DIR --cd DIR

runs without a window (the tests do this). `RAVENLOFT_SHOT=FILE.bmp RAVENLOFT_SHOT_AT=SECONDS` saves the picture once.
