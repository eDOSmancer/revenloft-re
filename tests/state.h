/* tests/state.h: the game state as fixtures name it (docs/REFACTOR.md 5.5 "State fixtures", step 3.10).
   The tests keep naming the original globals (g_party, ...) with the types they need; in the modular configuration
   those globals are members of the state objects of include/c2state.h (g_game, ...).  The runner generates each state
   object, in the modular configuration, as an object with a label per member under the original name
   (tools/refactor/testrun.py state_asm, link/modular/statemap.txt): in a unit test as a data stub, in a relinked game
   (tools/refactor/relink.py) in place of the product's object that defines it (the same uninitialised bytes).  So a
   driver's `extern` declaration of an original global reaches the member the code under test uses, in both
   configurations, and needs nothing from this header.
   What a fixture does need is this: its own DEFINITION of an original global that is a state member (an object the
   test provides instead of the game) must become a declaration in the modular configuration, where the generated
   object defines the label.  T_STATEDEF in front of the definition does that:
       T_STATEDEF unsigned char g_party[0x920];      (a definition in the reference, `extern` in modular)
   The members follow each other in the original order (link/modular/statemap.txt): a fixture that defines a larger
   object than the member (t_move2's 400 monster records) writes into the members behind it, as its own object did. */
#ifndef T_STATE_H
#define T_STATE_H
#ifdef TEST_MODULAR
#define T_STATEDEF extern
#else
#define T_STATEDEF
#endif
/* T_STATEDEF4: the same for a global that became a state member in phase 4 (lane 4.G3: g_camera, g_world_data) - a
   global of its own in the reference and in the phase 3 build (TEST_PHASE3), a member in the working tree's build */
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)
#define T_STATEDEF4 extern
#else
#define T_STATEDEF4
#endif
#endif
