; @fragment CODE1:a16060:1
; a16060.asm - CODE.1 assembler module (twin of the mouse part of CODE.2 a373e7.asm): the real-mode mouse callback
; (292 bytes of code).
; Entry point: pf_mouse_callback_stub, installed by mouse_install_handler as the int 33h function 0Ch event handler.
; Two local helpers save and restore the VGA register state around the C handler.
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
extrn pf_mouse_event_callback:near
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
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public pf_mouse_callback_stub
; Local helper of pf_mouse_callback_stub: saves the VGA state (copies the 0x55 bytes of g_vga_state to the callback
; stack area, reads and stores sequencer index and map mask, graphics controller index, mode and read map select) so
; that cursor drawing in the callback may reprogram the chip.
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
    pop eax
    pop edx
    pop ebx
    ret
    xchg ebx, ebx
; Local helper of pf_mouse_callback_stub: restores the VGA state saved by the helper above (copies the 0x55 bytes back
; to g_vga_state, then sequencer map mask and index, graphics controller mode, read map and index).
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
    out dx, al
    pop eax
    pop edx
    pop ebx
    ret
    xchg ebx, ebx
    nop
; pf_mouse_callback_stub - real-mode mouse callback thunk (int 33h function 0Ch handler), installed by
; mouse_install_handler.
; Called by the DOS extender with the mouse driver registers: eax = event mask, ebx = buttons, ecx = x, edx = y, esi
; = real-mode segment (converted to a linear address, si << 4). It saves all registers and segment registers,
; reloads DS with __GETDS, and if not already running (s_mouse_cb_busy re-entrancy flag) switches, with interrupts
; disabled for the switch, to a private stack (s_mouse_cb_stack), saves the VGA state, calls
; pf_mouse_event_callback(event, buttons, x, y, p) and restores everything. Ends with RETF as the callback must. CODE.2
; twin: same routine in a373e7.asm.
pf_mouse_callback_stub:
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
    call pf_mouse_event_callback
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
