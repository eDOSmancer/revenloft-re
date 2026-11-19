; Fixture: a public label at the start of the data that follows the module linked just before it, so that a driver
; can reach the end of that module's private data (the bytes in front of the label).  Used by tests/res/x86/t_strips.c
; (the LZSS ring that res_sprite_merge_strips uses as scratch) and the video tests.
.386p
DGROUP group _DATA
_DATA segment dword public use32 'DATA'
public fix_after_mod
fix_after_mod dd 0abcdef01h
_DATA ends
end
