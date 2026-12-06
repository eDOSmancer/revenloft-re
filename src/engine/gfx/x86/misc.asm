; @fragment CODE2:a373e7:1
; a373e7.asm - CODE.2 assembler module: HUD compass, mouse driver callback, cut-scene frame decoders and a set of
; mode-X page-transfer helpers (2174 bytes of code).
; Main entry points: view_draw_compass (called from world_step_and_render), pf_mouse_callback_stub (the real-mode mouse
; callback installed by mouse_install_handler), gfx_put_linear_row / cine_apply_column_delta /
; cine_copy_planar_picture / cine_unpack_rle_frame (cut-scene frame types, called from cine_decode_rle_frame and
; cine_run_command).
; All video code works on the 320x400 unchained VGA mode (mode X): four bit planes, 80 bytes per row per plane, two
; 0x8000-byte pages at 0xA0000 (page 1 starts at 0xA8000); the sequencer map mask (port 3C4h index 2) selects the
; written planes, the graphics controller read map select (port 3CEh index 4) the read plane.
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
extrn pf_mouse_event_callback:near
extrn gfx_set_clip:near
extrn gfx_draw_image_clipped:near
extrn res_get:near
extrn __GETDS:near
extrn g_text_buf:byte
extrn g_cine_buf:byte
extrn g_cine_pos:byte
extrn g_vars:byte
g_party_facing equ g_vars+000004h        ; state member g_vars.party_facing (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_vmode:byte
g_gfx_draw_page equ g_vmode+000011h        ; state member g_vmode.draw_page (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_vga_state:byte
extrn g_view_page_base:byte
extrn g_world_data:byte
g_res_base_hud equ g_world_data+0002c8h        ; state member g_world_data.res_base_hud (include/c2state.h; tools/refactor/statemap.py keeps the offset)
_DATA segment dword public use32 'DATA'
public g_compass_last_angle
g_compass_last_angle label byte
    db 0ffh, 0ffh, 0ffh, 0ffh
public g_compass_last_angle_page1
g_compass_last_angle_page1 label byte
    db 0ffh, 0ffh, 0ffh, 0ffh
s_compass_edge_shade label byte
    db 008h, 006h, 005h, 004h, 003h, 002h, 002h, 001h, 001h, 001h    ; 0005d8e8  ..........
    db 20 dup(0)    ; 0005d8f2
    db 001h, 001h, 001h, 002h, 002h, 003h, 004h, 005h, 006h, 008h    ; 0005d906  ..........
s_mouse_cb_busy label byte
    db 000h    ; 0005d910  .
s_mouse_cb_saved_seq_mask label byte
    db 000h    ; 0005d911  .
s_mouse_cb_saved_seq_index label byte
    db 000h    ; 0005d912  .
s_mouse_cb_saved_gc_mode label byte
    db 000h    ; 0005d913  .
s_mouse_cb_saved_gc_index label byte
    db 000h    ; 0005d914  .
s_mouse_cb_saved_gc_readmap label byte
    db 000h    ; 0005d915  .
s_mouse_cb_stack label byte
    db 4177 dup(0)    ; 0005d916
s_mouse_cb_stack_top label byte
    db 000h, 000h, 000h, 000h    ; 0005e967  ....
s_mouse_cb_saved_ss label byte
    db 000h, 000h    ; 0005e96b  ..
s_mouse_cb_saved_esp label byte
    db 55 dup(0)    ; 0005e96d
s_screenshot_name label byte
    db 053h, 043h, 052h, 045h, 045h, 04eh    ; 0005e9a4  SCREEN
s_screenshot_number label byte
    db 030h, 030h, 02eh, 04ch, 042h, 04dh, 000h    ; 0005e9aa  00.LBM.
s_screenshot_handle label byte
    db 000h, 000h, 000h, 000h    ; 0005e9b1  ....
s_screenshot_rows_left label byte
    db 000h, 000h, 000h, 000h    ; 0005e9b5  ....
s_screenshot_row_buf label byte
    db 320 dup(0)    ; 0005e9b9
s_screenshot_header label byte
    db 046h, 04fh, 052h, 04dh, 000h, 001h, 0f7h, 030h, 050h, 042h, 04dh, 020h, 042h, 04dh, 048h, 044h    ; 0005eaf9  FORM...0PBM BMHD
    db 000h, 000h, 000h, 014h, 001h, 040h, 001h, 090h, 000h, 000h, 000h, 000h, 008h, 000h, 000h, 000h    ; 0005eb09  .....@..........
    db 000h, 0ffh, 005h, 006h, 001h, 040h, 000h, 0c8h, 043h, 04dh, 041h, 050h, 000h, 000h, 003h, 000h    ; 0005eb19  .....@..CMAP....
s_screenshot_palette label byte
    db 768 dup(0)    ; 0005eb29
    db 042h, 04fh, 044h, 059h, 000h, 001h, 0f4h, 000h    ; 0005ee29  BODY....
s_screenshot_src_addr label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 0005ee31  ...............
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public view_draw_compass
public pf_mouse_callback_stub
public gfx_put_linear_row
public cine_apply_column_delta
public cine_copy_planar_picture
public cine_unpack_rle_frame
; Compass helper (local, called by view_draw_compass only): shades the left and right edges of the compass ribbon so
; that the strip fades out. For each of the 40 pixel columns of the window it looks up a darkening value in
; s_compass_edge_shade (0 = untouched, 8/6 = special end shapes) and subtracts it from the 14 pixel rows of that
; column in the current view page, plane by plane (map mask and read map are rotated per column).
; Registers: none in, all preserved.
L_000373f0:
    db 0c8h
    add byte ptr [eax], al
    add byte ptr [edi + 0x56], dl
    push ebx
    push ecx
    mov edi, dword ptr [g_view_page_base]
    add edi, 0x5663
    mov ecx, 0x28
    mov bh, 0x11
    mov bl, 0
    mov esi, offset s_compass_edge_shade
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
L_0003741c:
    mov dx, 0x3c4
    db 08ah, 0e7h    ; mov ah, bh (WASM encodes it differently)
    mov al, 2
    out dx, ax
    mov dx, 0x3ce
    db 08ah, 0e3h    ; mov ah, bl (WASM encodes it differently)
    mov al, 4
    out dx, ax
    mov ah, byte ptr [esi]
    cmp ah, 0
    je short L_0003748e
    push ecx
    push edi
    cmp ah, 8
    je short L_00037452
    cmp ah, 6
    je short L_00037476
    mov ecx, 0xe
L_00037448:
    sub byte ptr [edi], ah
    add edi, 0x50
    dec ecx
    jne short L_00037448
    jmp short L_0003748c
L_00037452:
    mov byte ptr [edi], 0xd
    add edi, 0x50
    mov byte ptr [edi], 0x50
    add edi, 0x50
    mov ecx, 0xa
L_00037463:
    sub byte ptr [edi], ah
    add edi, 0x50
    dec ecx
    jne short L_00037463
    mov byte ptr [edi], 0x50
    add edi, 0x50
    mov byte ptr [edi], 0xd
    jmp short L_0003748c
L_00037476:
    mov byte ptr [edi], 0x50
    add edi, 0x50
    mov ecx, 0xc
L_00037481:
    sub byte ptr [edi], ah
    add edi, 0x50
    dec ecx
    jne short L_00037481
    mov byte ptr [edi], 0x50
L_0003748c:
    pop edi
    pop ecx
L_0003748e:
    inc bl
    and bl, 3
    rol bh, 1
    adc edi, 0
    inc esi
    dec ecx
    jne short L_0003741c
    pop ecx
    pop edx
    pop esi
    pop edi
    leave
    ret
    xchg ebx, ebx
; view_draw_compass - redraw the compass ribbon of the HUD.
; Maps the party facing (0..359 degrees, g_party_facing) onto a 192-pixel wide ribbon strip: offset = 0x8c - (facing
; * 192 + 180) / 360, folded into the window. The ribbon image (HUD resource 0x2c) is drawn twice, side by side,
; through the 14 x 36 clip window at (0x114,0x8e)-(0x121,0xb1), then the edges are shaded and the clip is restored
; to the full screen. Skipped when the offset is the same as the last one drawn on this page (cache
; g_compass_last_angle[page]).
; Args: none (reads g_party_facing and g_gfx_draw_page). Result: none. Caller: world_step_and_render.
view_draw_compass:
    enter 4, 0
    pushad
    mov eax, dword ptr [g_party_facing]
    mov ebx, 0xc0
    mul ebx
    add eax, 0xb4
    adc edx, 0
    mov ebx, 0x168
    div ebx
    mov edx, 0x8c
    db 02bh, 0d0h    ; sub edx, eax (WASM encodes it differently)
    movsx eax, dx
    cmp eax, 0x13
    jg short L_000374d8
    add eax, 0xc0
L_000374d8:
    cmp eax, 0xd3
    jle short L_000374e4
    sub eax, 0xc0
L_000374e4:
    movzx ebx, byte ptr [g_gfx_draw_page]
    cmp eax, dword ptr [ebx*4 + g_compass_last_angle]
    je near ptr L_0003757b
    mov dword ptr [ebx*4 + g_compass_last_angle], eax
    mov dword ptr [ebp - 4], eax
    push 0xb1
    push 0x121
    push 0x8e
    push 0x114
    call gfx_set_clip
    add esp, 0x10
    push 0
    mov eax, dword ptr [g_res_base_hud]
    add eax, 0x2c
    push eax
    call res_get
    add esp, 8
    push eax
    mov eax, 0xa0
    sub eax, dword ptr [ebp - 4]
    push eax
    push 0x114
    push 0
    call gfx_draw_image_clipped
    add esp, 8
    pop eax
    add eax, 0xc0
    push eax
    push 0x114
    push 0
    call gfx_draw_image_clipped
    add esp, 0x10
    call L_000373f0
    push 0x13f
    push 0x18f
    push 0
    push 0
    call gfx_set_clip
    add esp, 0x10
L_0003757b:
    popad
    leave
    ret
    add byte ptr [eax], al
; Unused helper (no caller found): copies an 8-pixel wide column strip of the whole 400-row page into a chunky
; buffer.
; Stack args: buf (8 bytes per row, 400 rows), page (0/1), strip (byte offset of the strip in each 80-byte row is
; strip*2). For every row it reads two bytes of each of the four planes (read map select 0..3) and stores the 8
; pixels interleaved.
    enter 0, 0
    push esi
    push edi
    push ebx
    mov esi, dword ptr [ebp + 8]
    mov eax, dword ptr [ebp + 0xc]
    shl eax, 0xb
    or eax, 0xa000
    shl eax, 4
    mov edi, dword ptr [ebp + 0x10]
    shl edi, 1
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    mov ecx, 0x190
L_000375ae:
    push ecx
    mov bx, 4
    mov ecx, 4
L_000375b8:
    db 066h, 08bh, 0c3h    ; mov ax, bx (WASM encodes it differently)
    out dx, ax
    mov al, byte ptr [edi]
    mov byte ptr [esi], al
    mov al, byte ptr [edi + 1]
    mov byte ptr [esi + 4], al
    inc esi
    inc bh
    dec ecx
    jne short L_000375b8
    add esi, 4
    add edi, 0x50
    pop ecx
    dec ecx
    jne short L_000375ae
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; Unused helper (no caller found): copies one pixel column of the whole 400-row page into a linear buffer.
; Stack args: buf (400 bytes), page (0/1), x (pixel column 0..319; byte x/4 of each row, plane x & 3 via the read
; map select).
    enter 0, 0
    push esi
    push edi
    push ebx
    mov esi, dword ptr [ebp + 8]
    mov eax, dword ptr [ebp + 0xc]
    shl eax, 0xb
    or eax, 0xa000
    shl eax, 4
    mov edi, dword ptr [ebp + 0x10]
    shr edi, 2
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    mov eax, dword ptr [ebp + 0x10]
    and eax, 3
    db 086h, 0e0h    ; xchg al, ah (WASM encodes it differently)
    mov al, 4
    out dx, ax
    mov ecx, 0x190
L_0003761f:
    mov al, byte ptr [edi]
    mov byte ptr [esi], al
    inc esi
    add edi, 0x50
    dec ecx
    jne short L_0003761f
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; Unused helper (no caller found): inverse of the strip grab above. Writes an 8-pixel wide strip (8 bytes per row,
; 400 rows from buf) back to the page, two bytes per plane, with the map mask rotating through the four planes.
; Stack args: buf, page (0/1), strip (byte offset strip*2 in each row).
    enter 0, 0
    push esi
    push edi
    push ebx
    mov esi, dword ptr [ebp + 8]
    mov eax, dword ptr [ebp + 0xc]
    shl eax, 0xb
    or eax, 0xa000
    shl eax, 4
    mov edi, dword ptr [ebp + 0x10]
    shl edi, 1
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov ecx, 0x190
    mov dx, 0x3c4
L_00037660:
    push ecx
    mov bx, 0x102
    mov ecx, 4
L_0003766a:
    db 066h, 08bh, 0c3h    ; mov ax, bx (WASM encodes it differently)
    out dx, ax
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
    mov al, byte ptr [esi + 4]
    mov byte ptr [edi + 1], al
    inc esi
    shl bh, 1
    dec ecx
    jne short L_0003766a
    add esi, 4
    add edi, 0x50
    pop ecx
    dec ecx
    jne short L_00037660
    mov ax, 0xff02
    out dx, ax
    pop ebx
    pop edi
    pop esi
    leave
    ret
; Unused helper (no caller found): vertical slide of one pixel column. The column x of the destination page is
; rebuilt from two sources: the first "rows" rows are copied from the same column of the OTHER page (page ^ 1), the
; remaining 400 - rows rows come from the linear buffer.
; Stack args: buf (linear column, 400 bytes), page (0/1), rows (0..400), x (pixel column; map mask 1 << (x & 3),
; byte x/4).
    enter 0, 0
    push esi
    push edi
    pop ebx
    mov dx, 0x3c4
    mov ecx, dword ptr [ebp + 0x14]
    and ecx, 3
    mov eax, 1
    shl eax, cl
    db 086h, 0e0h    ; xchg al, ah (WASM encodes it differently)
    mov al, 2
    out dx, ax
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    mov eax, dword ptr [ebp + 0x14]
    and eax, 3
    db 086h, 0e0h    ; xchg al, ah (WASM encodes it differently)
    mov al, 4
    out dx, ax
    mov eax, dword ptr [ebp + 0xc]
    shl eax, 0xb
    or eax, 0xa000
    shl eax, 4
    mov edi, dword ptr [ebp + 0x14]
    shl edi, 2
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp + 0xc]
    xor eax, 1
    shl eax, 0xb
    or eax, 0xa000
    shl eax, 4
    mov esi, dword ptr [ebp + 0x14]
    shr esi, 2
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    mov ecx, dword ptr [ebp + 0x10]
    cmp ecx, 0
    je short L_0003770c
L_000376ff:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
    add esi, 0x50
    add edi, 0x50
    dec ecx
    jne short L_000376ff
L_0003770c:
    mov esi, dword ptr [ebp + 8]
    mov ecx, 0x190
    sub ecx, dword ptr [ebp + 0x10]
L_00037717:
    lodsb
    mov byte ptr [edi], al
    add edi, 0x50
    dec ecx
    jne short L_00037717
    mov dx, 0x3c4
    mov ax, 0xff02
    out dx, ax
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; Unused helper (no caller found): builds a 3200-byte pattern buffer. First copies 0x320 dwords from the third
; argument to the second, then overlays bytes of the first argument in a stipple whose density depends on the
; fourth: 0 = all 8 bytes of every group of 8, 1 = 6 of 8, 2 = 4 of 8, 3 = 2 of 8.
; Stack args: src, dst, base, level (0..3).
    enter 0, 0
    push esi
    push edi
    push ebx
    mov esi, dword ptr [ebp + 0x10]
    mov edi, dword ptr [ebp + 0xc]
    mov ecx, 0x320
    rep movsd
    mov esi, dword ptr [ebp + 8]
    mov edi, dword ptr [ebp + 0xc]
    mov ecx, 0x190
    cmp dword ptr [ebp + 0x14], 0
    jne short L_00037767
    shl ecx, 1
    rep movsd
    jmp short L_000377dd
L_00037767:
    cmp dword ptr [ebp + 0x14], 1
    jne short L_0003779b
L_0003776d:
    mov al, byte ptr [esi]
    mov byte ptr [edi + 1], al
    mov al, byte ptr [esi + 1]
    mov byte ptr [edi + 2], al
    mov al, byte ptr [esi + 3]
    mov byte ptr [edi + 3], al
    mov al, byte ptr [esi + 4]
    mov byte ptr [edi + 4], al
    mov al, byte ptr [esi + 6]
    mov byte ptr [edi + 5], al
    mov al, byte ptr [esi + 7]
    mov byte ptr [edi + 6], al
    add esi, 8
    add edi, 8
    dec ecx
    jne short L_0003776d
    jmp short L_000377dd
L_0003779b:
    cmp dword ptr [ebp + 0x14], 2
    jne short L_000377c3
L_000377a1:
    mov al, byte ptr [esi]
    mov byte ptr [edi + 2], al
    mov al, byte ptr [esi + 3]
    mov byte ptr [edi + 3], al
    mov al, byte ptr [esi + 4]
    mov byte ptr [edi + 4], al
    mov al, byte ptr [esi + 7]
    mov byte ptr [edi + 5], al
    add esi, 8
    add edi, 8
    dec ecx
    jne short L_000377a1
    jmp short L_000377dd
L_000377c3:
    cmp dword ptr [ebp + 0x14], 3
    jne short L_000377dd
L_000377c9:
    mov al, byte ptr [esi]
    mov byte ptr [edi + 3], al
    mov al, byte ptr [esi + 7]
    mov byte ptr [edi + 4], al
    add esi, 8
    add edi, 8
    dec ecx
    jne short L_000377c9
L_000377dd:
    pop ebx
    pop edi
    pop esi
    leave
    ret
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
; Local helper of pf_mouse_callback_stub: saves the VGA state (copies the 0x55 bytes of g_vga_state to the callback
; stack area, reads and stores sequencer index and map mask, graphics controller index, mode and read map select) so
; that the cursor drawing in the callback may reprogram the chip.
L_000377f0:
    push ebx
    push edx
    push eax
    mov ebx, 0x54
L_000377f8:
    mov al, byte ptr [ebx + g_vga_state]
    mov byte ptr [ebx + s_mouse_cb_stack], al
    dec ebx
    jge short L_000377f8
    mov dx, 0x3c4
    in al, dx
    mov byte ptr [s_mouse_cb_saved_seq_index], al
    mov al, 2
    out dx, al
    inc dx
    in al, dx
    mov byte ptr [s_mouse_cb_saved_seq_mask], al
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
    mov byte ptr [s_mouse_cb_saved_gc_readmap], al
    pop eax
    pop edx
    pop ebx
    ret
    xchg ebx, ebx
; Local helper of pf_mouse_callback_stub: restores the VGA state saved by the save helper above (copies the 0x55 bytes
; of g_vga_state back, then sequencer map mask, sequencer index, graphics controller mode, read map and index).
L_00037844:
    push ebx
    push edx
    push eax
    mov ebx, 0x54
L_0003784c:
    mov al, byte ptr [ebx + s_mouse_cb_stack]
    mov byte ptr [ebx + g_vga_state], al
    dec ebx
    jge short L_0003784c
    mov dx, 0x3c4
    mov al, 2
    mov ah, byte ptr [s_mouse_cb_saved_seq_mask]
    out dx, ax
    mov al, byte ptr [s_mouse_cb_saved_seq_index]
    out dx, al
    mov dx, 0x3ce
    mov al, 5
    mov ah, byte ptr [s_mouse_cb_saved_gc_mode]
    out dx, ax
    mov al, 4
    mov ah, byte ptr [s_mouse_cb_saved_gc_readmap]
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
; = real-mode segment (si << 4 gives the linear address passed as p). It saves all registers and segment registers, reloads DS with __GETDS, and if not already
; running (s_mouse_cb_busy re-entrancy flag) switches to a private stack (s_mouse_cb_stack), saves the VGA register
; image and the sequencer / graphics controller index, mask and mode registers (so that the interrupted drawing code
; is not disturbed), calls pf_mouse_event_callback(event, buttons, x, y, p) with p the linear address derived from esi and restores everything. Ends with RETF as
; the callback must.
; The 4 KB stack and the saved SS:ESP live in the data block above (s_mouse_cb_*).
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
    jne short L_00037909
    mov byte ptr [s_mouse_cb_busy], 1
    mov word ptr [s_mouse_cb_saved_ss], ss
    mov dword ptr [s_mouse_cb_saved_esp], esp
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
    call L_000377f0
    call pf_mouse_event_callback
    add esp, 8
    call L_00037844
    mov esp, dword ptr [s_mouse_cb_saved_esp]
    db 08eh, 015h
    dd offset s_mouse_cb_saved_ss    ; mov ss, word ptr [0xe96b] (WASM encodes it differently)
    mov byte ptr [s_mouse_cb_busy], 0
L_00037909:
    pop gs
    pop fs
    pop es
    pop ds
    popad
    popf
    retf
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    db 000h
; Screenshot helper (local): converts the 256-entry VGA palette read into s_screenshot_palette from 6-bit to 8-bit
; per channel (each of the 768 bytes shifted left by 2).
L_00037920:
    db 056h, 051h
    push eax
    mov esi, offset s_screenshot_palette
    mov ecx, 0x300
L_0003792d:
    shl byte ptr [esi], 2
    inc esi
    dec ecx
    jne short L_0003792d
    pop eax
    pop ecx
    pop esi
    ret
; Screenshot helper (local): writes the IFF "PBM" picture to the open DOS file handle in ebx. First the 0x338-byte
; header (FORM/BMHD 320x400, CMAP with the palette, BODY), then 400 rows of 320 pixels, each row gathered from the
; four planes of the page whose linear address is in s_screenshot_src_addr. Stops silently on a DOS write error.
L_00037938:
    pushad
    mov dword ptr [s_screenshot_handle], ebx
    mov dword ptr [s_screenshot_rows_left], 0x190
    mov edx, offset s_screenshot_header
    mov ecx, 0x338
    mov ah, 0x40
    int 0x21
    jb short L_000379cc
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov esi, dword ptr [s_screenshot_src_addr]
L_00037969:
    mov edi, 4
    mov ecx, 4
    mov ebx, 0
L_00037978:
    push esi
    push ecx
    push ebx
    mov ecx, 0x50
    mov edx, 0x3ce
    db 08bh, 0c7h    ; mov eax, edi (WASM encodes it differently)
    out dx, ax
    inc ah
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
L_0003798d:
    mov al, byte ptr [esi]
    mov byte ptr [ebx + s_screenshot_row_buf], al
    add ebx, 4
    inc esi
    dec ecx
    jne short L_0003798d
    pop ebx
    pop ecx
    pop esi
    inc ebx
    dec ecx
    jne short L_00037978
    mov edx, offset s_screenshot_row_buf
    mov ecx, 0x140
    mov ebx, dword ptr [s_screenshot_handle]
    mov ah, 0x40
    int 0x21
    add esi, 0x50
    dec dword ptr [s_screenshot_rows_left]
    jne short L_00037969
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
L_000379cc:
    popad
    ret
    xchg ebx, ebx
; Screenshot routine (no caller found in the game; apparently a debug leftover): saves the screen as SCREENnn.LBM.
; Stack arg: linear address of the page to dump. Tries to create SCREEN00.LBM, SCREEN01.LBM, ... with DOS function
; 5Bh (create new file) and counts the two digits of s_screenshot_number up while the file already exists (error
; 0x50); reads the palette with int 10h AX=1017h, converts it, writes the picture, closes the file and advances the
; number.
    enter 0, 0
    pushad
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [s_screenshot_src_addr], eax
L_000379dd:
    mov edx, offset s_screenshot_name
    mov eax, 0x5b00
    mov ecx, 0
    int 0x21
    jae short L_00037a0c
    db 066h, 03dh, 050h, 000h    ; cmp ax, 0x50 (WASM encodes it differently)
    jne short L_00037a51
    mov esi, offset s_screenshot_number
    inc byte ptr [esi + 1]
    cmp byte ptr [esi + 1], 0x3a
    jne short L_00037a0a
    inc byte ptr [esi]
    mov byte ptr [esi + 1], 0x30
L_00037a0a:
    jmp short L_000379dd
L_00037a0c:
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    push ebx
    mov edx, offset s_screenshot_palette
    mov ebx, 0
    mov ecx, 0x100
    mov eax, 0x1017
    int 0x10
    pop ebx
    call L_00037920
    call L_00037938
    mov eax, 0x3e00
    mov ebx, dword ptr [s_screenshot_handle]
    int 0x21
    mov esi, offset s_screenshot_number
    inc byte ptr [esi + 1]
    cmp byte ptr [esi + 1], 0x3a
    jne short L_00037a51
    inc byte ptr [esi]
    mov byte ptr [esi + 1], 0x30
L_00037a51:
    popad
    leave
    ret
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
; cine script reader: returns the next byte of the cut-scene buffer (g_cine_buf + g_cine_pos) in eax and advances
; g_cine_pos by 1.
L_00037a60:
    mov eax, dword ptr [g_cine_pos]
    add eax, dword ptr [g_cine_buf]
    movzx eax, byte ptr [eax]
    inc dword ptr [g_cine_pos]
    ret
    xchg ebx, ebx
    nop
; cine script reader: returns the next little-endian word of the cut-scene buffer in eax and advances g_cine_pos by
; 2.
L_00037a78:
    mov eax, dword ptr [g_cine_pos]
    add eax, dword ptr [g_cine_buf]
    movzx eax, word ptr [eax]
    add dword ptr [g_cine_pos], 2
    ret
    xchg ebx, ebx
; gfx_put_linear_row - writes one row of 320 pixels given as linear (chunky) bytes to a mode-X page.
; Stack args: src (320 bytes, pixel x at src[x]), row, byte column (4 pixels per byte), count (bytes per plane),
; page (0/1). The destination is 0xA0000 + page*0x8000 + row*80 + column*4. Four passes, one per plane: map mask
; 0x11 rotated left each pass (3C4h index 2, restored to 0xFF at the end), count bytes moved with movsb while the
; source steps by 4 (pixel x goes to plane x & 3).
; Also the local entry used by cine_unpack_rle_frame for each decoded row. Callers: cine_decode_rle_frame.
L_00037a90:
gfx_put_linear_row:
    enter 0, 0
    push ebx
    push edi
    push esi
    mov eax, dword ptr [ebp + 0x18]
    shl eax, 0xb
    add eax, 0xa000
    shl eax, 4
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp + 0xc]
    mov edx, 0x50
    imul edx
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp + 0x10]
    shl eax, 2
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov esi, dword ptr [ebp + 8]
    mov ah, 0x11
    mov al, 2
    mov dx, 0x3c4
    mov ebx, 4
L_00037acb:
    out dx, ax
    rol ah, 1
    mov ecx, dword ptr [ebp + 0x14]
    push edi
    push esi
L_00037ad4:
    movsb
    add esi, 3
    dec ecx
    jne short L_00037ad4
    pop esi
    pop edi
    inc esi
    dec ebx
    jne short L_00037acb
    mov ax, 0xff02
    out dx, ax
    pop esi
    pop edi
    pop ebx
    leave
    ret
; cine_apply_column_delta - cut-scene frame type 3: applies a column-run delta to the current page.
; Reads the script stream: group count; per group a column skip (words), then pairs of (row skip, run length) with
; the following bytes written straight down one pixel column (stride 80, plane map mask 0x11 << (x & 3), byte x/4).
; No args; the page and the stream come from g_cine_buf / g_cine_pos / g_gfx_draw_page. Caller: cine_run_command.
cine_apply_column_delta:
    enter 0x10, 0
    push ebx
    push esi
    push edi
    mov dword ptr [ebp - 0xc], 0
    call L_00037a78
    mov dword ptr [ebp - 4], eax
L_00037b02:
    cmp dword ptr [ebp - 4], 0
    je short L_00037b7e
    call L_00037a78
    add dword ptr [ebp - 0xc], eax
    call L_00037a78
    mov dword ptr [ebp - 8], eax
    mov dword ptr [ebp - 0x10], 0
    mov dx, 0x3c4
    mov eax, dword ptr [ebp - 0xc]
    db 066h, 025h, 003h, 000h    ; and ax, 3 (WASM encodes it differently)
    db 08ah, 0c8h    ; mov cl, al (WASM encodes it differently)
    mov ah, 0x11
    shl ah, cl
    mov al, 2
    out dx, ax
L_00037b34:
    cmp dword ptr [ebp - 8], 0
    je short L_00037b79
    call L_00037a78
    add dword ptr [ebp - 0x10], eax
    call L_00037a78
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    db 06bh, 045h, 0f0h, 050h    ; imul eax, dword ptr [ebp - 0x10], 0x50 (WASM encodes it differently)
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp - 0xc]
    shr eax, 2
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp + 8]
    shl eax, 0xf
    or eax, 0xa0000
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
L_00037b64:
    call L_00037a60
    mov byte ptr [edi], al
    add edi, 0x50
    inc dword ptr [ebp - 0x10]
    dec ecx
    jne short L_00037b64
    dec dword ptr [ebp - 8]
    jmp short L_00037b34
L_00037b79:
    dec dword ptr [ebp - 4]
    jmp short L_00037b02
L_00037b7e:
    pop edi
    pop esi
    pop ebx
    leave
    ret
    nop
; cine_copy_planar_picture - cut-scene frame type 8: copies a plane-major picture straight from the script buffer
; into the page.
; For plane 0..3 (map mask 1 << plane) it moves 0x5000 bytes (256 rows of 80) from the stream to the page starting
; at byte 0xff0 (row 51). Caller: cine_run_command.
cine_copy_planar_picture:
    enter 8, 0
    push ebx
    push edi
    push esi
    push ecx
    push edx
    mov esi, dword ptr [g_cine_buf]
    mov eax, dword ptr [ebp + 8]
    shl eax, 0xf
    or eax, 0xa0000
    add eax, 0xff0
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov dword ptr [ebp - 4], eax
    mov dword ptr [ebp - 8], 0
L_00037baf:
    mov dx, 0x3c4
    mov ah, 1
    mov cl, byte ptr [ebp - 8]
    shl ah, cl
    mov al, 2
    out dx, ax
    mov ecx, 0x5000
    rep movsb
    mov edi, dword ptr [ebp - 4]
    inc dword ptr [ebp - 8]
    cmp dword ptr [ebp - 8], 4
    jne short L_00037baf
    pop edx
    pop ecx
    pop esi
    pop edi
    pop ebx
    leave
    ret
; cine_unpack_rle_frame - cut-scene frame type 2: decodes 400 PackBits-style rows of 320 pixels from the script
; buffer into g_text_buf and puts every row on the page with gfx_put_linear_row.
; Per run byte c: c < 0x80 copies c+1 literal bytes, otherwise the next byte is repeated 0x101 - c times, until a
; row of 320 pixels is complete. Caller: cine_run_command.
cine_unpack_rle_frame:
    enter 0xc, 0
    push ecx
    push ebx
    push esi
    push edi
    mov dword ptr [ebp - 4], 0
    mov esi, dword ptr [g_cine_pos]
    add esi, dword ptr [g_cine_buf]
L_00037bf3:
    mov dword ptr [ebp - 8], 0
    mov edi, offset g_text_buf
L_00037bff:
    movzx ecx, byte ptr [esi]
    inc dword ptr [g_cine_pos]
    inc esi
    test ecx, 0x80
    jne short L_00037c1f
    inc ecx
    add dword ptr [ebp - 8], ecx
    add dword ptr [g_cine_pos], ecx
    rep movsb
    jmp short L_00037c37
L_00037c1f:
    mov eax, 0x101
    db 02bh, 0c1h    ; sub eax, ecx (WASM encodes it differently)
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    add dword ptr [ebp - 8], ecx
    movzx eax, byte ptr [esi]
    inc dword ptr [g_cine_pos]
    inc esi
    rep stosb
L_00037c37:
    cmp dword ptr [ebp - 8], 0x140
    jl short L_00037bff
    push esi
    push edi
    push dword ptr [ebp + 8]
    push 0x50
    push 0
    push dword ptr [ebp - 4]
    mov eax, offset g_text_buf
    push eax
    call L_00037a90
    add esp, 0x14
    pop edi
    pop esi
    inc dword ptr [ebp - 4]
    cmp dword ptr [ebp - 4], 0x190
    jne short L_00037bf3
    pop edi
    pop esi
    pop ebx
    pop ecx
    leave
    ret
_TEXT ends
end
