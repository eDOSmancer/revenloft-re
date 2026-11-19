; Executed-function coverage support (tests/fake/script/script.c, relink.py --cover):
; 1. a run-time initialisation entry (the C library's XI table, struct rt_init: near routine, priority 64 =
;    program level, after the library's own) that calls fk_cover_init before main: with a COVER.LST in the run
;    directory it arms the coverage, without one it returns at once;
; 2. fk_exc3, the DPMI exception handler for exception 3 (INT 3), installed by fk_cover_init through int 31h 0203h:
;    frame (32-bit DPMI): return EIP, CS, error code, then the faulting EIP, CS, EFLAGS, ESP, SS.  INT 3 is a trap:
;    the EIP is one past the CC byte.  It calls fk_cover_hit(address of the CC) with the program's DS / ES (kept in
;    the code object: CS has base 0 like DS in the flat model), which puts the original byte back and returns 1 if
;    the address is a patched function; then the EIP is moved back so that the function runs from its start.
.386p
extrn fk_cover_init:near
extrn fk_cover_hit:near
DGROUP group _DATA, XI
_DATA segment dword public use32 'DATA'
_DATA ends
XI segment word public use32 'DATA'
    db 0, 64
    dd fk_cover_init
XI ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT
public fk_exc3, fk_ds
fk_ds dw 0
fk_exc3:
    push ds
    push es
    push eax
    push ecx
    push edx
    mov ax, word ptr cs:fk_ds
    mov ds, ax
    mov es, ax
    mov eax, dword ptr [esp + 20 + 12]
    dec eax
    push eax
    call fk_cover_hit
    add esp, 4
    test eax, eax
    jz short notours
    dec dword ptr [esp + 20 + 12]
notours:
    pop edx
    pop ecx
    pop eax
    pop es
    pop ds
    retf
_TEXT ends
end
