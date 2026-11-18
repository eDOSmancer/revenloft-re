; Fixture for tests/unit/t_remap.c: a public label at the start of the data that follows the module a1c7a0 in the link,
; so that the driver can reach that module's colour map (the 256 bytes in front of the label; a private label there).
.386p
DGROUP group _DATA
_DATA segment dword public use32 'DATA'
public fix_after_map
fix_after_map dd 0abcdef01h
_DATA ends
end
