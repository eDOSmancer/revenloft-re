; Thunk for tests/proto/t_mcb.c: enter the mouse driver callback of CODE.2 (pf_mouse_callback_stub, a373e7.asm) the way the
; driver does - a far call with AX = event mask, BX = buttons, CX / DX = position, SI = extra word - and store the
; registers it returns with.   void fire_mouse(int ax, int bx, int cx, int dx, int si);   int reg_after[7];
.386p
DGROUP group _DATA
_DATA segment dword public use32 'DATA'
public reg_after
reg_after dd 7 dup(0)
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP
extrn pf_mouse_callback_stub:near
public fire_mouse
fire_mouse:
    push ebx
    push esi
    push edi
    push ebp
    mov eax, dword ptr [esp + 20]
    mov ebx, dword ptr [esp + 24]
    mov ecx, dword ptr [esp + 28]
    mov edx, dword ptr [esp + 32]
    mov esi, dword ptr [esp + 36]
    mov edi, 0x11223344
    mov ebp, 0x55667788
    push cs
    call pf_mouse_callback_stub
    mov dword ptr [reg_after], eax
    mov dword ptr [reg_after + 4], ebx
    mov dword ptr [reg_after + 8], ecx
    mov dword ptr [reg_after + 12], edx
    mov dword ptr [reg_after + 16], esi
    mov dword ptr [reg_after + 20], edi
    mov dword ptr [reg_after + 24], ebp
    pop ebp
    pop edi
    pop esi
    pop ebx
    ret
_TEXT ends
end
