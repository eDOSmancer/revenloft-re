; Data fixture for tests/proto/t_irq.c: the key list of CODE.2 m40700 (g_kbd_held_keys, the first object of that module's
; _BSS) is read by pf_key_held_remove as g_lzss_sprite_mode[count], i.e. through the LAST BYTE OF THE MODULE LINKED BEFORE IT
; (m3f960).  A test that links m40700 alone has to keep that byte directly ahead of the module's _BSS: this file is
; linked immediately before M40700.OBJ and ends its dword-aligned _BSS with it.
.386p
DGROUP group _BSS
_BSS segment dword public use32 'BSS'
    db 3 dup(?)
public g_lzss_sprite_mode
g_lzss_sprite_mode db ?
_BSS ends
end
