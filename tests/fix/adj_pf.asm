; Data fixture for the tests that link src/game/spells/cast.c (t_spl2.c, t_spl3.c): spell_cast sets the portrait flags
; g_portrait_dirty[caster] through the view PF = (unsigned char *)g_click_boxes - 0x72a (a STANDIN of cast.c that
; reproduces the original code generation), i.e. it relies on the original distance between the two objects.  As data
; stubs they would lie 6 bytes apart (only the imported stubs are generated), and PF would write 0x724 bytes ahead of
; the flags, wherever the linker put something there.  This file keeps the original block: the four portrait flags at
; +0, the spell panel flags at +0x727, g_click_boxes (0xb0 bytes) at +0x72a; everything zero, like the stubs.
.386p
DGROUP group _DATA
_DATA segment dword public use32 'DATA'
public g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3
public g_spellpanel_open, g_spellpanel_open_1, g_click_boxes
g_portrait_dirty    db 0
g_portrait_dirty_1  db 0
g_portrait_dirty_2  db 0
g_portrait_dirty_3  db 0
                    db 0727h - 4 dup (0)
g_spellpanel_open   db 0
g_spellpanel_open_1 db 0
                    db 0
g_click_boxes       db 0b0h dup (0)
_DATA ends
end
