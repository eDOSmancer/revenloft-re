; Fake mouse driver event (tests/fake): enter the game's mouse callback stub the way the driver does - a far call
; with AX = event mask, BX = buttons, CX / DX = position, SI = extra word.   void fk_fire(int ax, int bx, int cx, int dx);
.386p
_TEXT segment para public use32 'CODE'
assume cs:_TEXT
ifdef TEST_CODE1
extrn pf_mouse_callback_stub:near
STUBENTRY equ pf_mouse_callback_stub
else
extrn pf_mouse_callback_stub:near
STUBENTRY equ pf_mouse_callback_stub
endif
public fk_fire
fk_fire:
    push ebx
    push esi
    push edi
    push ebp
    mov eax, dword ptr [esp + 20]
    mov ebx, dword ptr [esp + 24]
    mov ecx, dword ptr [esp + 28]
    mov edx, dword ptr [esp + 32]
    xor esi, esi
    push cs
    call STUBENTRY
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret
_TEXT ends
end
