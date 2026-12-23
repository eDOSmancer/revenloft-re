# Gamepad control: design

> **Change of 2026-12-23 (the owner, after playing):** the wheels are pointed with the left stick, so that the right
> thumb can hold Y (Use) or B (Cast) while the left one points; the right stick still points while the left one is at
> rest (lane 6.V: whichever stick is pushed further points).  With a wheel open the party neither walks nor turns,
> also with `pad-pause 0`, and after it closed the sticks move the party again only once both are back in the middle.
> Where this document says the right stick points in a wheel, read the left stick.  The Spells wheel is no longer a
> ring of short names ("CLW": not readable) but a list of the spells' full names with their copies ("CURE LIGHT
> WOUNDS x2"), eight to a page over the portraits; the stick pushed down / up steps the highlighted line (held, it
> repeats; up from the first line: none), the highlight stays when the stick is let go, and letting B go casts the
> highlighted spell wherever the stick is (none highlighted: nothing).  Where this document describes the Spells
> wheel's segments, read the list's lines.  Every dim fill of the overlay is now a dark backdrop (black, two thirds
> opaque), and the line above a wheel or a pick and the D-pad marks on the portraits each get one: the overlay was hard
> to read over the portraits and the wooden panel (the owner, the same day).


Status: design accepted by the owner on 2026-12-11. The first slice (sticks and Attack) is lane 6.H, the second
(interact and pick up) lane 6.J, the third (the Weapons and Items wheels, Use, the favourites file, the pause option)
lane 6.K, the fourth (the Spells wheel, Cast, targets, spell favourites) lane 6.L, the fifth (the inventory screen) lane 6.N,
the sixth (every other screen) lane 6.O: all built.  The "as built" notes record where the slices differ from the design.

Scope: the SDL program only, behind a switch that is off by default. The DOS programs and the default builds do not
change. Mouse and keyboard keep working next to the pad.

## 1. Principles

1. **No cursor.** Nothing on the pad moves a pointer. Where the original needs a click, the pad layer decides the
   place and sends the click the game already understands.
2. **The party is controlled as a whole.** Attack, Use and Cast are party functions; a member is chosen only when
   the choice matters.
3. **The game's rules are not bypassed.** Every action goes through the game's own path (hand use, view click,
   inventory lift and place, spell cast), so cooldowns, refusals, sounds and side effects are the original ones.
   Where the pad does several original steps for the player (use from the pack, keys on locks), it performs exactly
   those steps.
4. **One member, one direction.** The four D-pad directions always mean the same four members, in every chooser.
5. **Layer separation.** The platform knows the pad and not the rules; the game knows an abstract pad state and not
   SDL. Overlays are drawn by the platform side from descriptions the game side provides.

## 2. Layout in the 3D view

| Control | Function |
|---|---|
| Left stick | Move; speed follows the deflection |
| Right stick left / right | Turn; rate follows the deflection |
| X | Attack with the whole party (held: repeats as hands become ready) |
| Y | Use: tap = the one usable item held; hold = Items wheel |
| A | Interact and pick up; hold on an item = choose who takes it |
| B | Cast: tap = repeat the last cast; hold = Spells wheel |
| D-pad | Open that member's wheels; choose a member as a target |
| LB / RB | Step the interact focus (with `pad-marker 1` only, lane 6.R); with a wheel open: previous / next page and wheel |
| LT | Automap (with the Weapons wheel open: put the pointed weapon in the left hand) |
| RT | Time of day (with the Weapons wheel open: put the pointed weapon in the right hand; as built: shown while held, the T key) |
| Start | Menu bar (as built: on the game's screens it closes the menu bar, skips a film, ends the rest and a typed entry) |
| Back | Inventory |

Free: both stick presses, right stick up / down, hold Start, hold Back. Pause, step mode, quick save and quick load
have no button (section 9).

All bindings, the dead zone and the stick scales are read from `RAVENLOFT.INI`.

## 3. Movement

- The sticks feed the values the original mouse-look mode feeds into the world step, so no movement rule changes:
  about 120 forward speeds, turn up to the keyboard's 10 degrees a step.
- In the original a sidestep replaces forward movement within one step. The left stick therefore follows its
  stronger axis (with hysteresis). Forward and turn, on two sticks, combine. True diagonal movement would be a rule
  change and is not part of this design.
- In step mode a stick push gives one move (a whole square, or 90 degrees), not a speed; held, it repeats after a delay
  as a held key does (lane 6.J, the owner's decision of 2026-12-11).

## 4. Attack (X)

One press goes through every living member who can act, and both hands, using the game's own hand action.

| Hand holds | Acts when |
|---|---|
| Melee weapon, or an empty hand the rules allow | That member has a monster in reach |
| Bow, sling | A hostile is visible ahead |
| Anything throwable (spear, knife, javelin, loose stones, loose arrows, oil, ...) | A hostile is visible ahead |
| Conjured spell item that is used up | A monster is in reach |
| Anything else (potion, wand, scroll, document, relic, shield) | Never |

- No swings at air: in the original a miss into nothing still costs the hand's recovery time, breaks the party's
  invisibility and plays the miss sound, and a melee attack can only ever affect a monster.
- A stone that is the ammunition of a sling in the member's other hand is not also thrown by hand.
- Rear members in dungeons attack only with what the rules allow from the rear rank.
- Only hands that are ready are pressed (pressing a hand in recovery leaves the game clock stopped in the
  original: register B520).

## 5. The wheels

Each member has three radial wheels, drawn on the member's own portrait.

| Wheel | Contents | Confirm |
|---|---|---|
| Weapons | Favourite weapons and shields in the pack, plus "empty hand" | LT = left hand, RT = right hand |
| Items | Usable items held or in the pack (potions, wands, scrolls, ...) | Uses it |
| Spells | Favourite memorised spells, with the copies left | Casts it |

**Opening and closing**
- D-pad direction: that member's wheels, on Weapons. Another direction switches member; the same direction closes.
- Hold Y: the Items wheel of the member who last used an item. Hold B: the Spells wheel of the last caster. In both,
  a D-pad direction switches member.
- Wheels opened by holding confirm on release; centring the stick before release cancels. A wheel opened from the
  D-pad confirms with A (Items, Spells) or LT / RT (Weapons).

**Inside a wheel**
- The right stick points at a segment. The left stick keeps moving the party when the world is running; turning is
  suspended.
- A wheel has up to eight segments per ring page. LB / RB step through the pages of a wheel and then to the next
  wheel; dots under the ring show the position.
- A member with no favourites of a kind shows everything usable of that kind.
- As built (lane 6.K): the pointed segment stays pointed when the stick is let go (A is pressed with the same thumb).
  The Items wheel holds what item_use_hand uses without a picker or with a direction only (potions, the ointment, the
  wands, the Holy Symbol of Ravenkind's fan of rays, scrolls whose spell needs nothing or a direction, the story items
  that need nothing, the ending item); items that need a monster or a member picked (the staff, most scrolls) join it
  with slice 4, documents and the items that open a screen with slice 6 (as built in lane 6.O: on the Items wheel - the
  documents, the magnifying glass, the automap's item; Use's tap still leaves them out).  The cleric's and the paladin's holy symbols
  do nothing from a hand in the original (item_use_hand has no case for them): they are no Items segment.
- As built (lane 6.L): the items that need a monster or a member picked (the staff, the scrolls of such spells) are on
  the Items wheel now, with the pick of section 5.4.  A Spells segment shows the spell's short name (the initials of
  its words: there is no picture of a spell); a member who cannot cast has no Spells wheel (LB / RB pass it by).

**Drawing**
- The ring is an overlay at the window's resolution, centred on the member's portrait and hand slots, confined to
  the bottom band of the screen. It never covers the 3D view.
- One line above the ring names the pointed item or spell with its copies or charges.

**Pause or run.** One option decides whether the world keeps running while a wheel, a chooser or a target pick is
open. It is in the options menu and in `RAVENLOFT.INI`.

### 5.1 Weapons wheel
- A swap is the game's own lift and place; the replaced item goes to the slot the new one came from, so a full pack
  never blocks a swap. A two-handed weapon empties the other hand as the rules say. (Lane 6.K: the rules empty no hand -
  hud_click_hand swaps only the one hand, and member_hand_usable makes the other hand unusable beside a two-handed
  weapon; the wheel does the same.)
- A bow shows the arrow count of the quiver.

### 5.2 Use (Y) and the Items wheel
- Tap Y with exactly one usable item held in the whole party: it is used at once. Otherwise tap does nothing and
  the wheel is the way. (As built: held by a member who can act; the ending item only through the wheel, which asks.)
- Items are used straight from the pack: the wheel puts the item in a hand, uses it with the normal hand action and
  puts back what was there. It borrows an empty hand first, then a hand with a shield or other non-weapon, then a
  weapon hand. It costs that hand's recovery time; with no ready hand the segment is dimmed.
- The relic that ends the game asks for confirmation.

### 5.3 Cast (B) and the Spells wheel
- Tap B repeats the last cast (same member, same spell) when a copy is left and the member's spell panel is not
  busy.
- After a cast the game keeps that pair's spell panel busy for a while; busy casters are dimmed.
- Conjured weapon spells put an item in a hand; Attack then uses it under the rules of section 4.
- As built (lane 6.L): the spell panel is one per pair (members 1 / 2, 3 / 4), so "busy" dims both members of the pair;
  its busy time (0x40 game-clock ticks) ends within a world step while the world runs - it shows while the world is
  held.  A cast is the mouse's clicks on the panel (icon, level tab, line), the panel put back as it was afterwards.
  The last cast that tap B repeats includes a cast made with the mouse.  "Can cast" is the panel's own test: caster
  bits and alive (a paralysed member casts, as with the mouse).

### 5.4 Targets
| The spell or item needs | How it is chosen |
|---|---|
| Nothing | Cast at once |
| A direction | Straight ahead (what the original does in step mode) |
| A monster | The nearest hostile ahead is marked; D-pad left / right steps, B confirms, A cancels |
| A party member | The four portraits are highlighted with their directions; a D-pad direction picks, A cancels |

A cancelled pick spends nothing.

As built (lane 6.L): the member pick also cancels with B; members the spell cannot reach (Cure Disease on a healthy
member, ...) are framed dim, without a direction mark, and their direction does nothing.  The monster pick offers the
hostile monsters a mouse click could pick, the one Attack's "ahead" finds marked first (else the one nearest the view's
centre); its marks are frames in the 3D view (the one overlay kind allowed there).  With no monster in view
(lane 6.M, the owner's decision: as with the mouse) the spell is cast, the item used, through the game's own path - its
"no visible creatures" message, then what the game does without a target: Slow, Hold Person, Hold Undead and Hold
Monster are aborted (nothing spent, the panel busy), Flame Strike and Ice Storm fail and spend the copy (their scrolls
are used up), the staff spends no charge but takes its cooldown; a wheel then closes as after any cast.  A monster in view
of which none is hostile (the mouse's picker would wait for a click there): the game's message, nothing cast.  Pause or
run governs the picks as it governs the wheels.

## 6. Interact and pick up (A)

- **Focus.** The pad keeps one thing in focus: the interactable nearest the centre of the view that the game's own
  click would act on from where the party stands (as built in lane 6.J: the click path's own tests - the cursor test
  alone gives the "something to click" shape for talk targets and clickable fixtures only, never for items, doors,
  switches or locks). It is marked with the game's "something to click" cursor shape. LB / RB step the focus when no
  wheel is open (since lane 6.R only with the marker on, below). Hostile monsters are not focus targets.
- **Aim (as built in lane 6.R).** A switch or a door is in the running only when it is aimed at: a point of its hit area
  (the switch's hit rectangle that the original's click tests, the door's leaf) lies in a picture column of the 3D view
  within `pad-aim` columns (RAVENLOFT.INI, `--pad-aim`, 0 .. 128, default 28) of the view's two middle columns; its
  point is then the one nearest the middle inside that band, and it competes with the other candidates by the nearest-to-
  centre rule as before (an aimed switch is near the middle by construction; an item lying nearer the middle still
  wins, as the mouse player's click there would take the item). Why: the owner, after lane 6.Q, decided "only when
  aimed" - every enabled switch was a candidate whether or not the wall's picture shows it, and nothing in a switch's
  data says it is hidden (the difference is in the wall's texture), so tapping A along walls found secret buttons that
  a mouse player has to find by pointing at the right spot. Doors get the same rule: some doors are drawn with the
  textures of plain walls (levels 12 - 14: secret doors). The rule holds for all switches and doors, with the marker
  on or off. Items, people to talk to, picture fixtures, wall pictures and locks keep the nearest-to-centre rule (all of
  them visible: sprites, the paintings' own textures, keyholes; the clickable fixtures and talk targets even change the
  original's cursor). Measured on the game's data (docs/REFACTOR.md 6.7 "Status: 6.R"): a switch on the facing wall
  one cell ahead spans view columns 115 .. 154 at the cell's centre (aimed with any tolerance; with 28 while turned up
  to about 22 degrees one way and 27 the other, or standing up to about a quarter cell aside); two cells ahead 122 .. 139; the few switches at a texture's
  side - level 6's four at 40 .. 75, level 29's one at 36 .. 78, level 10's one at 76 .. 110 - are aimed one cell ahead
  only by turning (step movement: from two cells ahead, 87 .. 104, inside the default band; level 10's also from one
  cell); a side wall's switch while walking past along the corridor's middle is never nearer than 45 columns to the
  middle (17 columns, about 9 degrees of turn, outside the default band), a side door the same.
- **LB / RB (as built in lane 6.R).** Without the marker (the default) LB / RB do nothing in the 3D view - an unseen
  step told what the picture does not; with `pad-marker 1` they step the focus as before. Their other jobs (the wheels'
  pages, the inventory's members, the automap's levels, the spell target pick) are unchanged.
- **Marker (as built in lane 6.Q).** The marker is off by default: the owner, after playing, found that it gave away
  secret buttons - an enabled switch is a focus candidate whether or not the wall's picture shows it, and the original's
  cursor never changes over a switch, so the marker told what the mouse never does. Setting `pad-marker` (RAVENLOFT.INI,
  `--pad-marker`): 0 never drawn (default), 1 drawn as lane 6.J built it (the cursor shape on the focus while the cursor
  is hidden for the pad). The focus itself, A and hold A's chooser are the same either way; without the marker A acts
  on the candidate nearest the view's centre, unseen. The spell target marks (5.3) and the inventory's highlight (7)
  are other marks and stay. Hold A opens the chooser only on a floor item (items are no secret). Lane 6.Q left A acting
  on a hidden switch in focus as on any other; lane 6.R's aim (above) closed that.
- **A** sends the game's left click at the focus: pick up, talk, remark, picture, door, switch, lock. With nothing
  in focus A does nothing (the original's "click the floor to walk" is dropped).
- **Picking up.** Tap A: the item goes straight to a pack by the game's own put-away rule (quiver, pouch, pack), to
  the member whose wheel was used last (as built in lane 6.K: the member of the last wheel action - an item used or a
  weapon put into a hand - or the member chosen last with hold A, at first the first member), else the next with room;
  a line says who took what. Hold A: the portraits light up and a D-pad direction
  chooses the member. With no room the item stays on the floor.
- **Locks.** A on a lock tries what the party has: a fitting key from any pack, then the thief's tools. The game's
  own messages report a wrong key or a lock that cannot be picked.

## 7. Inventory (Back)

The original screen, with a highlight frame instead of the cursor. A lifted item travels with the highlight; an
info line names the highlighted item or empty slot. The world is stopped, as in the original.

| Control | Action |
|---|---|
| Left stick or D-pad | Move the highlight |
| LB / RB | Previous / next member's column |
| A | Lift, place or swap |
| Hold A on an item | Give it to a member chosen on the D-pad |
| X | Quick equip a pack item (the game picks the slot by item type); an equipped item goes to the first free pack slot |
| Y | Mark or unmark as favourite (a star on the icon) |
| LT | Drop on the floor |
| RT | Throw ahead (closes the inventory) |
| R3 / L3 | Character sheet or pack, for this member / for all |
| B | Put a lifted item back; otherwise leave |

- **Pack grid:** slot by slot; past a column's edge the highlight enters the next member's column.
- **Paper doll:** the highlight uses the game's ten slot rectangles and moves to the nearest slot in the pushed
  direction (a fixed slot order is an option in `RAVENLOFT.INI`). Empty slots can be highlighted with a fainter
  frame. Placing needs no aiming: the game chooses the slot from the item type; position only decides which ring
  and which hand.
- **Party order:** highlight a name bar, A to lift the member, move sideways, A to place.
- **Containers and status icons:** A does what the click does.
- As built (lane 6.N): every action is the click the mouse makes at the highlighted place (the screen's own
  inventory_panel_click), so the rules are the game's.  The highlight's places are the name bars, the paper doll's ten
  hot spots (each at a point the click gives to it; with the off hand's container window open the right ring lies under
  the window and is no place), the window's slots and the pack slots; on a member's character sheet his name bar alone.
  The move is the nearest place in the pushed direction within a cone (no jump across the screen's edge); held, it
  repeats as a held stick in step movement.  X puts a pack item on the free hand / ring first, else the left one (the
  Weapons wheel's left: hand 0); what it replaces goes into the slot the item came from.  Hold A gives the item to the
  chosen member's first free pack slot (the item stays in place until a member is chosen).  LT is the screen's own drop
  (its D key): the item lands about 1.5 cells ahead, not at the party's feet (there only when blocked).  RT leaves the
  screen and throws as the view's click does.  B puts a lifted item back where it came from, else into a free pack slot;
  with no room anywhere it says so, and B again leaves with the item carried (the mouse's rule: the screen keeps
  nothing; slice 2's A puts it away in the view).  Back leaves too.  The status icons are not reached: their screens
  wait for a mouse click (slice 6; as built in lane 6.O: the three icons are places of the frame, A clicks them, A or B
  ends their screen).  The info line lies over the game's description bar (the screen has no free row);
  while an item is carried it reads "CARRIED > PLACE".  On this screen overlay items may lie anywhere on the picture (it
  is no 3D view): include/pf_overlay.h's `screen` items.

## 8. Favourites

- Marked with Y in the inventory (items) and in the spellbook (spells).  (Lane 6.N: Y in the inventory marks the highlighted item's kind - the carried item's while one is carried; a star on
  every item of that kind in sight.)
- An item's mark follows the item between slots and members.
- Kept in a small file next to each save slot, not inside the save, so saves stay readable by the original
  programs. To confirm before building: that items have a stable identity in the save.
- Lane 6.K's finding: they have none. An inventory slot holds an item number (struct party_member inv[]), the
  identified flag is the slot's, charges are per kind of charged item and container contents per container kind; an
  item on the floor is a number and a flag too. So a favourite is an item number for the whole party: the mark follows
  the item between slots and members (and to the floor and back), and holds for every item of that number. The file is
  `PADFAV.TXT` beside `SAVE.DAT` in the work directory (the save slot copy takes it along), one line `item N NAME` per
  favourite under the header `RAVENLOFT PAD FAVOURITES 1`; slice 4 adds spell lines, which this version skips.
- Lane 6.L: spell favourites by kind as well - a spell number for the whole party, one line `spell N NAME` each after
  the item lines (the header unchanged: lane 6.K's files load as before, and lane 6.K's reader skips the spell lines).
- Lane 6.O: Y in the spellbook (the memorisation screen of Pray / Memorize) marks the framed spell's number (either of its
  [-] / [+]); a star follows the spell's name.

## 9. Menus and other screens

- **Every other screen** (menu bar, options, save and load, spellbook, automap buttons, dialogue answers, title
  menu, character generation): D-pad or left stick moves a highlight, A selects, B goes back.
- **Spellbook:** as above, plus Y to mark a favourite spell.
- **Menu bar (Start):** the original entries (rest, pray, memorize, automap, load, save, quit, options). Step mode
  is a toggle here; the pause-or-run option is in options. Extra entries appear only with the pad switch on.
- **Message boxes:** A = yes or continue, B = no. B or Start skips intro, cinematics, travel and rest.
- **Text entry** (names, save names, map notes): the platform's on-screen keyboard where there is one, else a
  built-in letter grid.
- **No button:** pause, step mode, quick save, quick load.
- As built (lane 6.O; docs/fixes.md "B1131", sixth slice; include/engpad.h): the screens are the game's own loops; the
  engine's waits read the pad and give them the mouse and the keys they wait for, so every action is the screen's own
  click or key.  A message, a page of speech, a picture, a document, a status screen, the game over: A or B goes on (any
  mouse button does).  A screen with places: its own click targets, a frame on the highlighted one, the pointer the
  screen reads put there (its own hover highlight follows), A its left click, B its way out (the right click, its "no" /
  "done" / foot card, the menu bar's strip left).  The highlight starts on the screen's first place, a question's on
  "yes" (A = yes, as above); in the menu bar, the options and the answers the D-pad steps through them in order.  Step
  mode is not a menu bar entry: it is the options screen's own tenth row (a toggle there already), the pad's pause
  option its eleventh.  Start closes the menu bar too, skips films and the intro, ends the rest, and is Enter on the
  letter grid.  Text entry is always the built-in letter grid (A .. Z, 0 .. 9, - . , ', SPACE, DEL, OK, ESC; X deletes,
  Y space, Start Enter, B Esc - in character creation Backspace, Esc would leave it): the platform's keyboard is not
  used.  The automap: its buttons are the places, the right stick scrolls, LB / RB step the levels, the note modes place
  a note anywhere (a free point) and pick a note to delete.  Character creation: the cards; the second program's cursor
  is not hidden (it moves with the frame).  Quitting from the window: the engine's prompt answers A yes, B no.
- As built (lane 6.P): the pointer is the pad's at a screen's first step and while the pad is used; an idle pad leaves it
  to the mouse (its clicks act where it points, its cursor is drawn again).  A film reads B / Start (its Esc) at a frame's
  end only, as it reads the key: hold the button until the film stops.
- As built (lane 6.S; docs/REFACTOR.md 6.7 "Status: 6.S"): **the highlight's margin.**  A frame lies just outside what
  the player sees as the entry - one picture column to the left and right, two picture rows above and below its visible
  extent (include/padui.h PADOVL_ROUND) - and is drawn one picture column thick, so at every window size it touches the
  entry evenly on four sides (a column is as wide on screen as two rows are tall).  The visible extent is the game's own
  drawing, not the place its click takes: a button's picture (the menu bar's inside its dark outline, the confirmation's,
  the save / load slot's button with the slot's name), the check box's picture, a slider's whole framed track, the title
  menu's lit entry, a dialogue answer's number and text as wrapped, the leave-party portrait, a card, a pack slot's box, an
  item on the paper doll (both doll sizes), a status icon, the chooser's and the member pick's member box (hand buttons
  and portrait), the wheel's picture cell.  A short text whose letters are smaller than its cell (the letter grid, the
  Spells wheel's names) is framed round its letters by the platform (PF_OVL_TEXT_FRAMED).  The click point A uses stays
  where it was, inside the screen's own click box; which targets exist and how the highlight moves are unchanged.  A frame
  cut by the picture's edge (the menu bar's top) loses its band beyond the edge.  Not changed: the automap's buttons
  (framed round their click boxes - their pictures are part of the map's background, a flourish reaches a column or two
  past), the monster pick's mark (the monster's drawn rectangle, with its transparent margins), the wheel's dim field
  (wider than a member's panel: the ring needs it).  The pictures can be made headless: tools/port/ovlshot.py (the
  script's `wshot`: the window's own drawing into a texture of the window's size, read back).

## 10. What has to be added to the code

1. Platform: pad input (hot-plug, dead zone, scaling), the overlay drawing, the on-screen keyboard.
2. A pad interface between platform and game (sticks, buttons; overlay descriptions back).
3. Game side: the party attack, the focus list, the wheel contents and the "use from the pack" and "keys on locks"
   sequences, each built from existing operations.
4. Screen knowledge: about fifteen modal screens have no "I am active" flag today, and several screens have their
   hot rectangles in code, not tables; each needs a small export so the highlight knows where it can go.
5. The favourites file.

## 11. Slices

| Slice | Content | State |
|---|---|---|
| 1 | Sticks, Attack | Lane 6.H |
| 2 | Interact and pick up, focus marker, locks | Lane 6.J |
| 3 | Wheels: Weapons, Items (Use), favourites file, overlay, pause-or-run option | Lane 6.K |
| 4 | Spells wheel, Cast, targets | Lane 6.L |
| 5 | Inventory | Lane 6.N |
| 6 | Menus, dialogue, spellbook, automap, text entry, title and character generation | Lane 6.O |

Each slice is tested before it is changed: the pure mapping functions as unit tests, the game-side sequences as
integration tests against the original operations they replace, and a headless end-to-end run with a virtual pad.

## 12. Known effects on play

- Using items from the wheel is faster than through the inventory, and with the world paused it costs no time at
  all; fights get somewhat easier than with the mouse. Accepted by the owner.
- Attack never wastes a swing or a missile; the original lets the player do both.
