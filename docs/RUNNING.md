# Running the game on a modern system (SDL3)

The SDL3 program runs the game - the title and character creation (CODE.1) and the game (CODE.2) - as one native
program on Linux, from your own copy of the game's files. Nothing of the game is in this repository.

## Drop-in: the program in the game's folder

1. Install the DOS game as usual (or copy an installed game folder from another computer: the names may be in any case).
   The folder holds `CODE.1`, `CODE.2`, `R.EXE`, `INFO.DAT`, `RES0` ...
2. Copy `ravenloft` (and, from a release archive, `libSDL3.so.0` beside it) into that folder.
3. Start `ravenloft` there, with no arguments (a double click, or `./ravenloft`).

The game's CD is found by itself, in this order: `--cd DIR|IMAGE` or `RAVENLOFT_CD`; in the game folder a sub-directory
holding the CD's files (any name, e.g. `CD`, with `RLOFT` inside), then a CD image (`.iso`, a cue sheet `.cue` or GOG's
`.ins` with its `.bin` / `.gog`, read in place - nothing is unpacked into the folder), then the same in the two folders above the game folder (a shop's installation keeps
`game.iso` beside `GAME/RLOFT`); then the drive the installer wrote
into `INFO.DAT` (Windows: `E:` and every CD-ROM drive) or a mounted CD (`/media`, `/run/media`, `/mnt`, `/cdrom`).
Without a CD the game starts as the DOS game does with an empty drive (it stops with "Unable to open resource file"
when its resource files are on the CD); the program says on stderr where it looked.

The game folder is found the same way: `--game DIR`, else the program's own folder, else the current folder, else
`RAVENLOFT_GAME`.  If none holds the game, the program names the files it looked for and the places.

The game writes its saves (`SAVE00` .. `SAVE10`), `WORK` and `AUTOMAPS` in the folder, byte for byte as the DOS game
does: the folder stays usable by the DOS game (DOSBox) and the other way round.

Settings: the options below on the command line, or one per line without the dashes in an optional `RAVENLOFT.INI` in
the game folder (`scale 3`, `fullscreen`, `aspect 4:3`, `opl2`, `no-sound`, `cd CD-IMAGE.ISO`); the command line wins.
Alt+Enter switches between the window and full screen.  The defaults: a window of twice the game's size that can be
resized (whole-number steps; `aspect 4:3` for the monitor's picture), music on the emulated OPL3 and the digital effects.

## What you need

- the installed game directory of the DOS release (the files `RES0` .. `RES8`, `LEVELS.DAT`, `INFO.DAT`, `SAMPLE.AD`,
  `A32*.DLL`, `SAVE00` ...), writable: the game writes its saves, `WORK` and `AUTOMAPS` there, as under DOS;
- the CD's files (a mounted CD, a CD image, or a copy of its files): the resource files `RES9` .. `RES12`, the films and
  the speech are read from it;
- to build: gcc and g++ with 32-bit support (`gcc -m32`), SDL 3 with its 32-bit library (`pkg-config sdl3`; on
  Arch-based systems the 64-bit package plus `lib32-sdl3`), python3, and the repository's DOS build set up as
  README.md describes (`make reference`, `make IMPL=c`): the program is built from the same objects as the host build
  and takes the assembler modules' data from the reference image.  The 64-bit program builds without that, below.

## Build without the DOS toolchain

    make SDL=1 BITS=64 STANDALONE=1    # build/sdl-direct-64-standalone/ravenloft
    make ci-test BITS=64 STANDALONE=1  # the tests that need no game data

needs only gcc / g++, python3 and the 64-bit SDL 3 (no Watcom compiler, no DOSBox-X, no game files): what the build
takes from the DOS build - the object list, the maps' data order, the assembler objects' data, the gap bytes between
objects - is committed in `link/sdl/` (tools/port/sdlfacts.py).  The program is the one `make SDL=1 BITS=64` builds but
the bytes of the Watcom C library's variables between the game's objects, which the repository does not hold (they are
zero; `make sdl-compare`).  After a change of the game's sources, the DOS build's side is brought up to date with
`make SDL=1 && make SDL=1 BITS=64 && make sdl-facts` (`make sdl-facts-check` fails until then).  The GitHub workflows
(`.github/workflows/ci.yml` on every push, `release.yml` on a tag `v*`) build it this way.

The tests run without the DOS build too (lane 6.U; with the game data, GAMEDIR / GAMEISO):

    make sdl-test BITS=64 STANDALONE=1               # unit tests, backend contract, e2e scenarios of the standalone program
    make HOST=1 BITS=64 STANDALONE=1; make test HOST=1 BITS=64 STANDALONE=1    # the game's suite as 64-bit programs
    make layout-audit SDL=1 BITS=64 STANDALONE=1

what the native test tools take from the DOS build (the object lists and names, the maps, image bytes, the FIX=all
build's objects) is committed in `link/facts/` (tools/port/dosfacts.py; the Watcom library's bytes masked as above); with
STANDALONE=1 they open no file of the DOS build.  The e2e steps that compare with a DOS run of a FIX build take the saved
run (`--fix-dos=saved`, `make fix-goldens FIX=...` once, which needs the DOS toolchain).  `make gates` (the routine gate)
runs everything this way.  After a change of the game's sources that changes the DOS build, `make dos-facts` (the DOS
toolchain: it builds IMPL=c and FIX=all, then records the native tools' runs against them, about the time of `make gates`)
writes `link/facts/` and `link/sdl/` anew; `make dos-facts-check` (a row of `make gates FULL=1`) fails until then.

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

or with `RAVENLOFT_GAME` and `RAVENLOFT_CD` in the environment, or with no arguments from the game's folder (above).
The CD (a directory or an image) is mounted at the drive letter that the game's `INFO.DAT` names (the installer wrote
it there).

Options:

| option | |
|---|---|
| `--scale N` | window size N x 640 x 400 (default 2); the window can be resized, the picture keeps integer steps |
| `--aspect 4:3` | the picture as a VGA monitor showed it (4:3) instead of square pixels |
| `--fullscreen` | full screen |
| `--opl2` | music on an OPL2 (Ad Lib / Sound Blaster) instead of the OPL3 of the Sound Blaster Pro 2 |
| `--no-sound` | no sound device (as "none" in the DOS set-up) |
| `--cd DIR\|IMAGE` | the CD's files or its image (default: found, see "Drop-in") |
| `--no-cd` | no CD, as an empty CD drive |
| `--game DIR` | the installed game (default: found, see "Drop-in") |
| `--sound-cfg` | the sound configuration of the game's own `SOUND.CFG` instead of this program's (FM music, Sound Blaster digital effects); music devices other than FM play as FM |
| `--irq sync` / `--irq signal` | how the timer, keyboard and mouse interrupts reach the game: at the game's next call into the platform (`sync`, the default and the only mode of the direct backend; on the machine build a signal only as a safety net for an interrupt that waited 20 ms) or, on the machine build (`BACKEND=machine`), by a POSIX signal that interrupts it wherever it is (`signal`, Linux); also `RAVENLOFT_IRQ` |

## The release and the faithful program

The released program (the GitHub release archive) is built with the fixes of the release set on (docs/fixes.md "The
release set"; its `README.txt` lists them, `FIX.TXT` in the archive names them): `make SDL=1 BITS=64 STANDALONE=1
FIX=release`.  The faithful program - every switch off, the game as the DOS original plays it - is the default build:
`make SDL=1 BITS=64 STANDALONE=1` (release v0.1.1 is that build).  In the released program the 3D view is drawn at the
display's rate with the camera interpolated between the world steps; `RAVENLOFT_PRESENT=0` in the environment, the
option `--present 0` or the line `present 0` in `RAVENLOFT.INI` turns that off (one picture per world step, as the
original; the environment wins over the option).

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

## Controls

Keyboard and mouse work as in the DOS game (the keypad walks and turns, the mouse clicks the movement panel, the hand
buttons and the view, Space switches mouse look).

**Game pad (only in a program built with `FIX=B1131`: the released program from v2.0.0 on, `FIX=release`, `make SDL=1 FIX=B1131` or `FIX=all` - docs/fixes.md
"B1131", docs/gamepad.md).**  Any pad SDL maps (XInput, DirectInput, the usual Bluetooth / USB pads); the first one
connected is used, a pad plugged in later is taken when none is, and when it is unplugged the next one takes over.
Keyboard and mouse keep working alongside.  The whole game can be played with the pad alone: the 3D view, the inventory,
and (slice 6) every other screen - the menu bar and its menus, saving and loading, the dialogues, the spellbook, the
automap, the rest, the pictures and documents, the films, the title menu and character creation.

**The cursor.**  At the first pad input (a stick out of its dead zone or any button) the mouse cursor disappears, with
a carried item drawn as the cursor (the item stays carried); moving the mouse or pressing a mouse button shows it
again, the next pad input hides it again.  A hidden cursor does nothing by itself: it clicks nothing, and resting at
the top edge it does not open the menu bar.  The pad's focus is not marked in the 3D view: a marker on everything A
can act on would give secret buttons away.  With `pad-marker 1` it is marked, while the cursor is hidden, with the
game's own "something to click" cursor shape.

| pad | does |
|---|---|
| left stick up / down | walk ahead / back, speed proportional to the deflection |
| left stick left / right | sidestep (the stick gives one axis at a time: the one deflected more; the other takes over only when it leads clearly) |
| right stick left / right | turn, rate proportional to the deflection (10 degrees a step at full deflection) |
| X, the left face button (Attack) | every member whose hand is ready attacks: a melee weapon or bare hands swing only when a monster is in reach, a bow, a sling, a thrown weapon (spear, knife, javelin, the returning axe and dagger, loose stones and arrows, oil) fires / is thrown only when a hostile monster is visible straight ahead; potions, wands, scrolls, documents and other items are never used.  Held, it attacks again as each hand becomes ready |
| A, the bottom face button (Interact), tapped | the game's own click on the thing in focus: an item on the floor is picked up and goes straight into a pack (arrows into the quiver, sling stones into a pouch in hand, anything else into the first free pack slot) - of the member chosen last (at first the first member), else the next living member with room; the message line says who took it; nobody with room: "NOT ENOUGH SPACE IN INVENTORY." and the item stays on the floor.  A door opens or closes, a switch is pulled, a person is talked to, a picture is looked at.  A lock: the party's key that fits (or a key ring holding it) is tried, else the thief's tools, else any other key - the game says "wrong key" or that the lock cannot be picked; with nothing to try a message says so; the key or tools go back where they were (tools can break, as with the mouse).  Nothing in focus: nothing happens.  With an item still carried on the (hidden) cursor, A first puts that item away and does nothing else |
| A held on an item (0.44 s) | the portraits light up with a direction mark each: the D-pad direction of a member gives the item to that member (and makes him the first choice for the next tap); letting A go or pressing B without a direction cancels, the item stays on the floor |
| LB / RB (the shoulder buttons) | with `pad-marker 1` only: the focus to the next thing to the left / right (with wrap round); unmarked (the default) they do nothing in the 3D view |
| D-pad left / up / down / right | open the wheels of member 1 / 2 / 3 / 4 (the portraits from left to right) on the Weapons wheel; another direction switches member, the same one (or B) closes |
| Y (Use), tapped | the one usable item held in the whole party is used (a potion, a wand, a scroll that needs no target or only a direction, ...); with none or several held nothing happens |
| Y held (0.44 s) | the Items wheel of the member who used an item last opens; a D-pad direction switches member; pointing the left stick at an item and letting Y go uses it, letting Y go with the stick centred cancels |
| B (Cast), tapped | the last spell cast is cast again - the same member, the same spell (also a cast made with the mouse on the spell panel) - when he has a copy left and can cast now; otherwise nothing.  In a wheel, the Spells list or the pick-up chooser B closes / cancels instead |
| B held (0.44 s) | the Spells list of the member who cast last (at first the first member who can cast) opens; a D-pad direction switches member; the left stick pushed down / up steps the highlighted spell (held, it repeats), letting B go casts the highlighted spell wherever the stick is; with none highlighted (up from the first line) letting B go cancels |
| Back | the inventory screen (below), when no wheel, chooser or pick is open |
| Start | the menu bar (below), when no wheel, chooser or pick is open |
| LT (the left-hand button) | the automap, when no wheel is open (with the Weapons wheel open: the left hand) |
| RT (the right-hand button), held | the time of day on the message line, when no wheel is open (with the Weapons wheel open: the right hand) |

**The inventory screen** (slice 5).  The game's own screen, as a portrait click opens it (the world stands still); a
frame marks the highlighted place instead of the cursor, a line over the description bar names the item there (or the
empty place: "EMPTY LEFT HAND"), after the name of the carried item and ">" while one is carried, whose picture moves
with the frame.  Every action is the click the mouse makes there, so the game's rules hold as they are (which slot an
item fits, classes, two-handed weapons, quivers and pouches, containers and their weight limits, the fixed spell items).

| pad | on the inventory screen |
|---|---|
| left stick, D-pad | the frame to the nearest place in that direction: the pack slots, the paper doll's slots, the open container window's slots, the name bars at the top; past a column's edge into the next member's; held, it repeats after `pad-step-delay` steps every `pad-step-repeat` steps |
| LB / RB | the previous / next member's column (the same place) |
| A | lift the item, place the carried one there (or swap; on a container in the pack it goes inside, as a click does); on the paper doll the game picks the slot by the item's kind, the frame's side picks the ring or the hand.  On a name bar: the member is lifted (framed), the frame moves along the name bars, A puts him there (the party order), B cancels |
| A held on an item (0.44 s) | the members' columns light up with their D-pad marks: a direction gives the item to that member (his first free pack slot); letting A go or B cancels |
| X (the attack button) | quick equip: a pack or container item onto the paper doll (the free hand / ring first, else the left one; what it replaces goes into its slot); an item of the paper doll into the first free pack slot |
| Y (the use button) | mark / unmark the item's kind as a favourite (a star on every item of that kind) |
| LT (the left-hand button) | drop: the item (lifted first if none is carried) goes down as the screen's D key drops it - about one and a half cells ahead, at the party's feet when that is blocked |
| RT (the right-hand button) | throw: the item (lifted first) is thrown straight ahead and the screen closes - as a click on the view with a carried item |
| R3 / L3 | the character sheet or the pack of the highlighted member / of all members (the sheet button's left and right click) |
| B, Back | a lifted item back where it was (else into a free pack slot); otherwise the screen closes.  With no room anywhere it stays carried ("NO ROOM: LT DROPS, B LEAVES"): B again closes the screen with it on the cursor, as the mouse leaves it |

The status icons (load, ailments, effects) are places of the frame too (slice 6): A shows the icon's screen, A or B ends it.

**Every other screen** (slice 6).  The game's own screens, as the mouse and the keyboard use them: a frame marks the
highlighted button, entry, card or answer (the screen's own highlight follows it where it has one), and every action is
the screen's own click or key.

| pad | on the game's screens |
|---|---|
| left stick, D-pad | the frame to the next place in that direction (in a list - the menu bar, the options, the answers - the next one in its order); held, it repeats |
| A | the left click at the framed place; on a slider of the options held while left / right move the handle |
| B, Back | the screen's way out: the menu bar closes, the options, the save and load screens and the answers are left (their right click), "done" in the spellbook, "no" in a question, the foot card ("back") in character creation |
| Start | the menu bar closes; a film, the intro and the rest are skipped / ended (their Esc); Enter on the letter grid |
| A or B on a message, a page of speech, a picture, a document, a status screen, the game over | goes on (any mouse button does) |
| Y in the spellbook | mark / unmark the framed spell a favourite (a star after its name; the Spells wheel then shows only the member's favourites) |
| right stick, LB / RB in the automap | scroll the map, the previous / next level; in its add-note mode the D-pad moves the place of the note, A starts it there |
| A / B on the quit prompt | yes / no |

**Typing** (a save's name, a map note, a character's name, the manual's word): a grid of letters, digits and - . , '
with SPACE, DEL, OK and ESC appears on the screen.  The D-pad moves in it, A types the framed key, X deletes, Y is a space,
Start ends the entry (Enter), B is Esc (in character creation B deletes: Esc would leave it).

**The menu bar** (Start): Rest (B or Start ends the rest), Pray and Memorize (the spellbooks), Automap, Load, Save, Quit
(it asks), Options.  Step movement is the options screen's tenth row (its step movement check box), the pad's own "Pad Wheels Pause"
its eleventh.  Pause, quick save and quick load have no button (the keyboard's P, S, Shift-R).

**The wheels** (slice 3).  A ring of up to eight item pictures over the member's portrait, one line above it naming
the pointed item (with its charges, the bow's arrows, "x2" for two of a kind), dots under it for the pages.  The left
stick points at an item (or the right one, whichever is pushed further: the right thumb holds Y or B, the left one
points); the item stays pointed when the stick is let go.  While a wheel is open the sticks neither walk nor turn (also
with `pad-pause 0`), and after it closed they move the party again only once they are back in the middle (a
screen the used item opens, the magnifying glass or a document, waits for the left stick to come back too).  LB / RB go
to the previous / next page and on to the other wheel.  The wheels, the Spells list and the lines above them are drawn
on a dark translucent backdrop, so that they stay readable over the portraits and the wooden panel.
- *Weapons*: the weapons and shields in the member's pack, and "empty hand".  LT puts the pointed one into the left
  hand, RT into the right hand; what the hand held goes into the slot the new item came from (a full pack is no
  obstacle).  "Empty hand" puts the hand's item into the first free pack slot.  The wheel stays open.
- *Items*: the items in the hands and in the pack that can be used at once or straight ahead (potions, the ointment,
  wands - their fire goes straight ahead -, scrolls whose spell needs no target or a direction, the story items that
  need nothing).  A uses the pointed item: from the pack it is put into a free hand (else a hand with a shield or
  another item, else a weapon hand), used with the hand button and put back; that hand's recovery time follows.  An item
  no ready hand can use is drawn dimmed ("NOT READY").  The item that ends the game asks first ("END THE GAME? A: YES"):
  A again uses it, any other button cancels.  Items that need a monster or a member picked, documents and the other
  items that open a screen are not on the wheel yet (later slices).
- *Spells* (slice 4): the third wheel of a member who can cast - his memorised spells with copies left, since
  2026-12-23 a list of their full names, one line each with the copies when more than one ("CURE LIGHT WOUNDS x2"),
  eight to a page, over the portraits under the line that names the highlighted spell.  The left stick (or the right)
  pushed down highlights the first line, then the next; up the previous, and up from the first line none; held, it
  steps again after 0.44 s and then every 0.22 s.  The highlight stays where it is when the stick is let go, and a list
  just opened, another member's or another page waits for the stick to come back to the middle first.  A (or letting B
  go, when B held it open) casts the highlighted spell - the pad does on the spell panel what the mouse does (the caster's icon,
  the level's tab, the spell's line), so the copy spent, the message and the panel's short busy time are the game's;
  the panel is left as it was.  While the member is dead or his pair's spell panel is busy after a cast (members 1 and
  2 share one panel, 3 and 4 the other) his spells are dimmed ("CANNOT CAST", "BUSY") and A does nothing.  A member who
  cannot cast has no Spells wheel; mage spells are missing in body armour (but elven chain on an elf), as on the panel.
- *Targets* (slice 4): a spell (from the Spells list or Cast's tap) or an item that needs nothing acts at once, one that needs a direction goes straight
  ahead.  One that needs a party member (the cures, the protections, ...) opens the member pick: the portraits of the
  members it can reach light up with their direction marks, the others are dimmed; a D-pad direction picks, A or B
  cancels.  One that needs a monster (Slow, Hold Person, Flame Strike, the staff, ...) opens the monster pick: the
  hostile monsters in view that a mouse click could pick are framed in the view, the one straight ahead (Attack's rule)
  or else the one nearest the middle lit; D-pad left / right (or LB / RB) step to another, B casts, A cancels; with no
  monster in view it is cast (used) as with the mouse: the game's "no visible creatures...", then what the game does
  without a target (most spells are aborted and spend nothing; Flame Strike and Ice Storm fail and spend the copy or the
  scroll; the staff spends no charge).  A cancelled pick spends nothing.  The
  Items wheel now also holds the scrolls of such spells and the staff; Use tapped counts them too.
- With favourites (below) a wheel shows only the member's favourites of that wheel; a member with none shows
  everything.
- While a wheel, the pick-up chooser or a target pick is open the world stands still (setting `pad-pause`, also an eleventh line of the
  game's options screen while a pad is connected); with `pad-pause 0` it runs on, but the party stands: both
  sticks point in the wheel instead of walking and turning.

**Favourites.**  Y on the inventory screen marks an item's kind (slice 5).  They are kept per saved game in
`PADFAV.TXT` beside `SAVE.DAT` (the work directory, copied into each save slot with the game's other files; the DOS
programs copy it along and ignore it): a text file, one line `item N NAME` per favourite after the line
`RAVENLOFT PAD FAVOURITES 1`; it can be written by hand (N the item's number in OBJECTS.DAT; the name is not read).  A
favourite is an item kind: every item of that number is one, whoever carries it (the save has no other identity for an
item).  Slice 4 adds spell favourites, one line `spell N NAME` each (N the spell's number: mage spells 0 .. 79 as
level - 1 times 10 plus the index in the level, priest spells 80 and up the same way); a spell favourite holds for every
member who has memorised it; a file without spell lines (slice 3's) loads as before.  Spells are marked with Y in
the spellbook (slice 6).
**The focus** is the thing nearest the middle of the view that a mouse click there would act on from where the party
stands: an item on the floor (up to about two cells ahead: nearer, it lies below the view; farther, it is too small to
click), a person to talk to, a picture fixture, a door that reacts to a click, a switch, a lock (its keyhole).  Hostile
monsters are never in focus (X attacks them), nor a thing where the click would hit a hostile monster standing in
front of it: A never attacks.  A switch or a door counts only when it is aimed at - the middle of the view on it, give
or take `pad-aim` columns: face it, as a mouse player points at it (a secret button is found by aiming at the right
spot, not by tapping A along the walls).  A switch one cell ahead is aimed when you face its wall; one at the side of
its picture may need a small turn, or a step back.  Unmarked (the default), the focus is what is nearest the middle of
the view and LB / RB do nothing there.

With step movement on (the game's option), a stick moves one cell or turns 90 degrees when it is pushed out of the
centre; held, it moves again after 5 world steps (about half a second) and then every step - as a key held down does
(the keyboard's own repeat).  Unlike the keyboard, the party stops as soon as the stick is let go (the keypad's speed
builds up while a key is held, so the party walks on for some cells after the key is released).

Settings (options, or lines of `RAVENLOFT.INI` without the dashes, e.g. `pad-deadzone 6000`):

| option | default | |
|---|---|---|
| `--pad-deadzone N` | 8000 | the dead zone of the sticks and triggers in raw units (0 .. 32000 of 32767) |
| `--pad-forward N` | 120 | the walking speed at full deflection (the mouse look's units; 120 is about the game's top speed); negative inverts |
| `--pad-turn N` | 160 | the turn rate at full deflection (160: 10 degrees a step); negative inverts |
| `--pad-strafe N` | 160 | the sidestep speed at full deflection (the keypad's limit); negative inverts |
| `--pad-attack B` | x | the Attack button: a b x y back guide start ls rs lb rb up down left right lt rt (the face buttons by the Xbox names: a bottom, b right, x left, y top) |
| `--pad-interact B` | a | the Interact button (the same names) |
| `--pad-prev B`, `--pad-next B` | lb, rb | the focus to the left / to the right (with `pad-marker 1` only) |
| `--pad-member1 B` .. `--pad-member4 B` | left, up, down, right | the buttons that choose members 1 .. 4 (the portraits from left to right) in the chooser |
| `--pad-step-delay N` | 5 | step movement: the world steps a stick is held before it repeats (0 .. 100; 0: no repeat) |
| `--pad-step-repeat N` | 1 | step movement: then one move every N world steps (1 .. 100) |
| `--pad-hold N` | 4 | the world steps A is held for the chooser, Y for the Items wheel, B for the Spells wheel (1 .. 100; a step is 1 / 9.1 s) |
| `--pad-use B` | y | the Use button (tap: the one usable item held; hold: the Items wheel) |
| `--pad-left-hand B`, `--pad-right-hand B` | lt, rt | with the Weapons wheel open: the pointed weapon into the left / right hand |
| `--pad-pause N` | 1 | 1: the world stands while a wheel, the chooser or a target pick is open; 0: it runs on (the options screen changes it for the session) |
| `--pad-cast B` | b | the Cast button (tap: the last cast again; hold: the Spells wheel); B stays the cancel of the chooser, the wheels and the member pick, and confirms the monster pick |
| `--pad-inventory B` | back | opens the inventory screen; there it closes it as B does |
| `--pad-sheet B`, `--pad-sheet-all B` | rs, ls | on the inventory screen: the sheet or the pack of the highlighted member / of all |
| `--pad-doll-order N` | 0 | on the inventory screen: 0 the frame goes to the nearest paper doll slot; 1 up / down step through the slots in a fixed order (head, amulet, body, key / quiver, gloves, left hand, right hand, left ring, right ring) |
| `--pad-menu B` | start | the menu bar in the 3D view (on the game's screens Start also closes it, skips a film and ends a typed entry) |
| `--pad-marker N` | 0 | 0: what A would act on is not marked in the 3D view (a marker gave secret buttons away) and LB / RB do not step it; 1: the game's hand cursor is drawn on it, LB / RB step it |
| `--pad-aim N` | 28 | A acts on a switch or a door only when it is aimed at: its hit area within N picture columns of the 3D view's middle (0 .. 128 of the view's 256 columns; 0: the middle itself) |

The speeds and times are per world step: without `FIX=B1124` (the world on a fixed clock) a slower machine walks
slower, as with the keypad.  Nobody has played the second to sixth slices with a real pad yet, nor looked at the
wheels, the picks, the frames and the letter grid on a screen: the controls are tested with SDL's virtual pad and in the
game's own code (docs/REFACTOR.md 6.7 "Status: 6.H", "Status: 6.J", "Status: 6.K", "Status: 6.L", "Status: 6.N",
"Status: 6.O").  In character creation (the second program) the mouse cursor stays visible and moves with the frame.

## Without a display

    SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy build/sdl-direct/ravenloft --game DIR --cd DIR

runs without a window (the tests do this; they also set `RAVENLOFT_PAD=0`, with which a game pad plugged into the
machine is not read). `RAVENLOFT_SHOT=FILE.bmp RAVENLOFT_SHOT_AT=SECONDS` saves the picture once.
