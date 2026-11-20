; Data fixture for tests/engine/view/t_cast.c: the plane mask tables g_sintab_block_a_part (m2c0c0, 100 bytes, the
; contents of src/app/code2/main_data.c) and the bytes behind them.  The run helper of view_draw_walls looks up the
; mask of a run as table[start plane * 8 + run length] (+4, +0x24, +0x44) without a bound on the run length (B161): a
; run of more than eight columns reads past the 100 bytes, in the game into g_level and the SINTAB parameters behind
; the table.  As a data stub the table would be followed by whatever the linker put there; here it is followed by
; 0x400 pinned bytes: g_level's initial value (-1) and zeros.
.386p
DGROUP group _DATA
_DATA segment dword public use32 'DATA'
public g_sintab_block_a_part
g_sintab_block_a_part label byte
    db 0, 0, 0, 0, 0, 1, 3, 7, 0fh, 0fh, 0fh, 0fh, 0fh, 2, 6, 0eh
    db 0eh, 0eh, 0eh, 0eh, 0eh, 4, 0ch, 0ch, 0ch, 0ch, 0ch, 0ch, 0ch, 8, 8, 8
    db 8, 8, 8, 8, 8, 0, 0, 0, 0, 1, 3, 7, 0fh, 0, 0, 0
    db 1, 3, 7, 0fh, 0fh, 0, 0, 1, 3, 7, 0fh, 0fh, 0fh, 0, 1, 3
    db 7, 0fh, 0fh, 0fh, 0fh, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    db 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 3, 0, 0, 0
    db 0, 0, 1, 3
    db 0ffh, 0ffh, 0ffh, 0ffh
    db 03fch dup (0)
_DATA ends
end
