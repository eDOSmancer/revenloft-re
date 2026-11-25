/* @modular CODE2 */
/* Voice samples (docs/REFACTOR.md 4.6, engine/audio): used by the dialogues, the cut-scene commands and the HUD.  Moved
   here from src/game/script/dialogue.c by lane 4.M1 (engine code in a game file, docs/refactor/reclass.csv); compiled
   with that module's options (m23f70, link/modular/CODE2/order.txt). */
#include "c2snd.h"

/* snd_play_voice: play voice sample `sample` (sound resource type 10), then switch the sound resource type back to 6. */
void snd_play_voice(int sample) { snd_sfx_set_res_type(10); snd_sfx_play(sample); snd_sfx_set_res_type(6); }
