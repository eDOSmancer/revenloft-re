; Fixture of tests/unit/t_snd.c: m38210 calls ten sound-library entry points as cdecl (symbol with a leading underscore),
; m37d20 as plain stack-convention names.  The driver's fakes carry the plain names; these are the underscore aliases.
.386p
IFNDEF TEST_CODE1
_TEXT segment dword public use32 'CODE'
assume cs:_TEXT
extrn FUN_00045a0c:near
public _FUN_00045a0c
_FUN_00045a0c:
    jmp FUN_00045a0c
extrn FUN_00046254:near
public _FUN_00046254
_FUN_00046254:
    jmp FUN_00046254
extrn FUN_000465df:near
public _FUN_000465df
_FUN_000465df:
    jmp FUN_000465df
extrn FUN_000462be:near
public _FUN_000462be
_FUN_000462be:
    jmp FUN_000462be
extrn FUN_0004669c:near
public _FUN_0004669c
_FUN_0004669c:
    jmp FUN_0004669c
extrn FUN_000466bb:near
public _FUN_000466bb
_FUN_000466bb:
    jmp FUN_000466bb
extrn FUN_000466c5:near
public _FUN_000466c5
_FUN_000466c5:
    jmp FUN_000466c5
extrn FUN_0004685d:near
public _FUN_0004685d
_FUN_0004685d:
    jmp FUN_0004685d
extrn FUN_0004687b:near
public _FUN_0004687b
_FUN_0004687b:
    jmp FUN_0004687b
extrn FUN_00046885:near
public _FUN_00046885
_FUN_00046885:
    jmp FUN_00046885
_TEXT ends
ENDIF
end
