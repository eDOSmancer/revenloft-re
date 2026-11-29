; Data fixture: 0x20 zero bytes of uninitialised data directly behind the _BSS of the module linked just before it.
; tests/platform/dos/t_irq.c adds 14 keys to CODE.2's 12-byte held-key list (pf_key_held_add has no bound, B163): the
; 13th and 14th land behind the list, in the game in g_dos_find_buf (m40d80).  These bytes are pinned instead of being
; whatever the linker put there (since step 3.9z the input queue's slot bytes, which the drain then rewrites).
.386p
DGROUP group _BSS
_BSS segment dword public use32 'BSS'
    db 20h dup (?)
_BSS ends
end
