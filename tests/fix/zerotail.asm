; Data fixture: 0x80 zero bytes directly behind the data of the module linked just before it.  For a function that
; indexes past the end of its module's last table (tests/game/ui/t_item.c: party_max_carry / party_encumbrance_level
; read rows past the 22-row g_encumbrance_limits, B162 - in the game the data of the next modules): the bytes behind
; the module are pinned instead of being whatever the linker put there.
.386p
DGROUP group _DATA
_DATA segment dword public use32 'DATA'
    db 80h dup (0)
_DATA ends
end
