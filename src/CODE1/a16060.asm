; a16060.asm - assembler module of CODE.1 (292 bytes of code)
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
extrn mouse_event_callback:near
extrn __GETDS:near
extrn g_vga_state:byte
_DATA segment dword public use32 'DATA'
s_pad_00031360 label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 00031360  ........
s_mouse_cb_busy label byte
    db 000h    ; 00031368  .
s_mouse_cb_saved_map_mask label byte
    db 000h    ; 00031369  .
s_mouse_cb_saved_seq_index label byte
    db 000h    ; 0003136a  .
s_mouse_cb_saved_gc_mode label byte
    db 000h    ; 0003136b  .
s_mouse_cb_saved_gc_index label byte
    db 000h    ; 0003136c  .
s_mouse_cb_saved_read_map label byte
    db 000h    ; 0003136d  .
s_mouse_cb_stack label byte
    db 4177 dup(0)    ; 0003136e
s_mouse_cb_stack_top label byte
    db 000h, 000h, 000h, 000h    ; 000323bf  ....
s_mouse_cb_saved_ss label byte
    db 000h, 000h    ; 000323c3  ..
s_mouse_cb_saved_esp label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 000323c5  .......
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
public mouse_callback_stub
; ---- FUN_00016060
L_00016060:
    push ebx
    push edx
    push eax
    mov ebx, 0x54
L_00016068:
    mov al, byte ptr [ebx + g_vga_state]
    mov byte ptr [ebx + s_mouse_cb_stack], al
    dec ebx
    jge short L_00016068
    mov dx, 0x3c4
    in al, dx
    mov byte ptr [s_mouse_cb_saved_seq_index], al
    mov al, 2
    out dx, al
    inc dx
    in al, dx
    mov byte ptr [s_mouse_cb_saved_map_mask], al
    mov dx, 0x3ce
    in al, dx
    mov byte ptr [s_mouse_cb_saved_gc_index], al
    mov al, 5
    out dx, al
    inc dx
    in al, dx
    mov byte ptr [s_mouse_cb_saved_gc_mode], al
    dec dx
    mov al, 4
    out dx, al
    inc dx
    in al, dx
    mov byte ptr [s_mouse_cb_saved_read_map], al
    org $
    pop eax
    pop edx
    pop ebx
    ret
    xchg ebx, ebx
; ---- FUN_000160b4
L_000160b4:
    push ebx
    push edx
    push eax
    mov ebx, 0x54
L_000160bc:
    mov al, byte ptr [ebx + s_mouse_cb_stack]
    mov byte ptr [ebx + g_vga_state], al
    dec ebx
    jge short L_000160bc
    mov dx, 0x3c4
    mov al, 2
    mov ah, byte ptr [s_mouse_cb_saved_map_mask]
    out dx, ax
    mov al, byte ptr [s_mouse_cb_saved_seq_index]
    out dx, al
    mov dx, 0x3ce
    mov al, 5
    mov ah, byte ptr [s_mouse_cb_saved_gc_mode]
    out dx, ax
    mov al, 4
    mov ah, byte ptr [s_mouse_cb_saved_read_map]
    out dx, ax
    mov al, byte ptr [s_mouse_cb_saved_gc_index]
    org $
    out dx, al
    pop eax
    pop edx
    pop ebx
    ret
    xchg ebx, ebx
    nop
mouse_callback_stub:
    pushf
    pushad
    push ds
    push es
    push fs
    push gs
    cld
    call __GETDS
    push ds
    pop es
    cmp byte ptr [s_mouse_cb_busy], 0
    jne short L_0001617a
    mov byte ptr [s_mouse_cb_busy], 1
    mov word ptr [s_mouse_cb_saved_ss], ss
    mov dword ptr [s_mouse_cb_saved_esp], esp
    cli
    mov dword ptr [s_mouse_cb_stack], eax
    mov ax, ds
    db 08eh, 0d0h    ; mov ss, eax (WASM rejects it)
    mov esp, offset s_mouse_cb_stack_top
    mov eax, dword ptr [s_mouse_cb_stack]
    and esi, 0xffff
    shl esi, 4
    push esi
    push edx
    push ecx
    push ebx
    push eax
    call L_00016060
    call mouse_event_callback
    add esp, 8
    call L_000160b4
    mov esp, dword ptr [s_mouse_cb_saved_esp]
    db 08eh, 015h
    dd offset s_mouse_cb_saved_ss    ; mov ss, word ptr [0x23c3] (WASM encodes it differently)
    mov byte ptr [s_mouse_cb_busy], 0
L_0001617a:
    pop gs
    pop fs
    pop es
    pop ds
    popad
    popf
    retf
_TEXT ends
end
