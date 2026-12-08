; @modular CODE2
; sprscale.asm - CODE.2: math_abs and the scaled sprite drawer of the 3D view (view_draw_scaled_sprite and its local
; helpers; C reference src/engine/view/sprscale.c), with the drawer's data.  The last part of the original module
; a45680 (vmath.asm, src/thirdparty/ail/ail.asm, this file; lane 5.V).  The code begins at 469a7h, directly behind
; the AIL code and not at a paragraph: the segment is byte aligned, so that the modular build lays the three objects
; out as the one module was (its data, dword aligned, directly behind the AIL data at 60450h).
.386p
DGROUP group _DATA
_TEXT segment byte public use32 'CODE'
_TEXT ends
extrn res_get:near
extrn pf_video_set_plane_mask:near
extrn g_opt_sprite_dither:byte
extrn g_sintab_param1:byte
extrn g_sintab_param5:byte
extrn g_sintab_shade_max:byte
extrn g_sintab_tile_count:byte
extrn g_vmode:byte
g_gfx_draw_page equ g_vmode+000011h        ; state member g_vmode.draw_page (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_view:byte
g_view_columns equ g_view+000400h        ; state member g_view.columns (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_game:byte
g_tile_data_ptr equ g_game+0019c8h        ; state member g_game.tile_data_ptr (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_world_data:byte
g_shade_table equ g_world_data+0002b0h        ; state member g_world_data.shade_table (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_sintab_block_a_part:byte
_DATA segment dword public use32 'DATA'
; @fragment CODE2:a45680:2
s_sprite_row_offset label byte
    db 000h, 000h, 000h, 000h    ; 00060450  ....
s_scaler_saved_bytes label byte
    db 128 dup(0)    ; 00060454
s_scaler_saved_words label byte
    db 256 dup(0)    ; 000604d4
s_run_mask_first label byte
    db 000h    ; 000605d4  .
s_run_mask_mid label byte
    db 000h    ; 000605d5  .
s_run_mask_last label byte
    db 000h    ; 000605d6  .
s_sprite_scaler_table label byte
    db 000h, 000h, 000h, 000h    ; 000605d7  ....
s_sprite_column_ptr label byte
    db 000h, 000h, 000h, 000h    ; 000605db  ....
s_sprite_run_len label byte
    db 000h, 000h, 000h, 000h    ; 000605df  ....
s_sprite_run_col label byte
    db 000h, 000h, 000h, 000h    ; 000605e3  ....
s_sprite_shade_word label byte
    db 000h, 000h, 000h, 000h, 000h    ; 000605e7  .....
; @modular CODE2
_DATA ends
_TEXT segment byte public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
; @fragment CODE2:a45680:6
public math_abs
public view_draw_scaled_sprite
; @fragment CODE2:a45680:10
; math_abs - absolute value of a 32-bit integer (stack arg, result in eax). Callers: mon_nearest_hostile_dist,
; party_motion_update.
math_abs:
    mov eax, dword ptr [esp + 4]
    test eax, eax
    jge short L_000469b1
    neg eax
L_000469b1:
    ret
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
; Scaled sprite helper: calls a routine of the precompiled SINTAB scaler code. Stack args: routine pointer, count
; (ecx), source (esi), destination (edi).
L_000469c0:
    enter 0, 0
    push edi
    push esi
    push ecx
    mov edi, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x10]
    mov ecx, dword ptr [ebp + 0xc]
    call dword ptr [ebp + 8]
    pop ecx
    pop esi
    pop edi
    leave
    ret
; Scaled sprite helper: draws one run of adjacent screen columns of the sprite with the scaler routine. The run
; (s_sprite_run_col = first screen column, s_sprite_run_len = columns, s_sprite_column_ptr = source column data) is
; turned into the page address (draw page + row offset * 80 + column / 4), the plane masks of the first, middle and
; last byte of the run (s_run_mask_*) are computed, and the scaler is called once per plane group with the shade
; word given on the stack (low and high byte = the two shade values alternating per row).
L_000469d8:
    enter 0xc, 0
    push ebx
    push edi
    push esi
    mov eax, 0x800
    movzx edx, byte ptr [g_gfx_draw_page]
    mul edx
    add eax, 0xa000
    shl eax, 4
    mov dword ptr [ebp - 4], eax
    mov eax, dword ptr [s_sprite_row_offset]
    mov edx, 0x50
    imul edx
    add eax, dword ptr [g_sintab_param5]
    mov edx, dword ptr [s_sprite_run_col]
    sar edx, 2
    db 003h, 0c2h    ; add eax, edx (WASM encodes it differently)
    add dword ptr [ebp - 4], eax
    mov eax, dword ptr [s_sprite_run_col]
    and eax, 3
    shl eax, 3
    add eax, dword ptr [s_sprite_run_len]
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov al, byte ptr [ebx + g_sintab_block_a_part + 04h]
    mov byte ptr [s_run_mask_first], al
    mov al, byte ptr [ebx + g_sintab_block_a_part + 024h]
    mov byte ptr [s_run_mask_mid], al
    mov al, byte ptr [ebx + g_sintab_block_a_part + 044h]
    mov byte ptr [s_run_mask_last], al
    mov edi, dword ptr [s_sprite_column_ptr]
    mov esi, dword ptr [s_sprite_scaler_table]
    mov dword ptr [ebp - 0xc], edi
L_00046a5b:
    movsx ebx, word ptr [edi]
    cmp ebx, 0
    je near ptr L_00046b0e
    movzx ebx, word ptr [esi + ebx]
    mov dword ptr [ebp - 8], ebx
    add dword ptr [ebp - 8], esi
    movzx eax, byte ptr [esi + ebx]
    mov byte ptr [esi + ebx], 0xc3
    push eax
    movsx ebx, word ptr [edi + 4]
    movzx ebx, word ptr [esi + ebx]
    db 003h, 0deh    ; add ebx, esi (WASM encodes it differently)
    movsx eax, word ptr [edi + 2]
    add eax, dword ptr [ebp + 8]
    mov dword ptr [ebp - 0xc], eax
    add edi, 6
    mov al, byte ptr [s_run_mask_first]
    push eax
    call pf_video_set_plane_mask
    add esp, 4
    push dword ptr [ebp - 4]
    push dword ptr [ebp - 0xc]
    push dword ptr [ebp + 0xc]
    push ebx
    call L_000469c0
    add esp, 0x10
    mov al, byte ptr [s_run_mask_mid]
    cmp al, 0
    je short L_00046ad7
    push eax
    call pf_video_set_plane_mask
    add esp, 4
    mov eax, dword ptr [ebp - 4]
    inc eax
    push eax
    push dword ptr [ebp - 0xc]
    push dword ptr [ebp + 0xc]
    push ebx
    call L_000469c0
    add esp, 0x10
L_00046ad7:
    mov al, byte ptr [s_run_mask_last]
    cmp al, 0
    je short L_00046aff
    push eax
    call pf_video_set_plane_mask
    add esp, 4
    mov eax, dword ptr [ebp - 4]
    add eax, 2
    push eax
    push dword ptr [ebp - 0xc]
    push dword ptr [ebp + 0xc]
    push ebx
    call L_000469c0
    add esp, 0x10
L_00046aff:
    xchg esi, ebx
    mov esi, dword ptr [ebp - 8]
    pop eax
    mov byte ptr [esi], al
    xchg esi, ebx
    jmp near ptr L_00046a5b
L_00046b0e:
    pop esi
    pop edi
    pop ebx
    leave
    ret
    nop
; Scaled sprite helper: draws the current run with shading. Without the sprite dither option (g_opt_sprite_dither ==
; 0) it draws the whole run once with the shade word and swaps the two shade bytes for the next run; with the option
; it draws the run column by column, alternating the shade bytes per column (checkerboard dither of the darkening).
L_00046b14:
    enter 0, 0
    push esi
    push edi
    cmp byte ptr [g_opt_sprite_dither], 0
    jne short L_00046b42
    push dword ptr [s_sprite_shade_word]
    push dword ptr [ebp + 8]
    call L_000469d8
    add esp, 8
    mov eax, dword ptr [s_sprite_shade_word]
    db 086h, 0e0h    ; xchg al, ah (WASM encodes it differently)
    mov dword ptr [s_sprite_shade_word], eax
    jmp short L_00046b95
L_00046b42:
    push dword ptr [s_sprite_run_len]
    push dword ptr [s_sprite_run_col]
    mov edi, dword ptr [s_sprite_shade_word]
    mov esi, dword ptr [s_sprite_run_len]
    mov dword ptr [s_sprite_run_len], 1
L_00046b64:
    db 08bh, 0c7h    ; mov eax, edi (WASM encodes it differently)
    test dword ptr [s_sprite_run_col], 1
    je short L_00046b74
    db 086h, 0e0h    ; xchg al, ah (WASM encodes it differently)
L_00046b74:
    push eax
    push dword ptr [ebp + 8]
    call L_000469d8
    add esp, 8
    inc dword ptr [s_sprite_run_col]
    dec esi
    jne short L_00046b64
    pop dword ptr [s_sprite_run_col]
    pop dword ptr [s_sprite_run_len]
L_00046b95:
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; Scaled sprite helper: finds the line from which the scaler code must be cut at the bottom. Stack args: scaler
; routine, value. Walks the table of line lengths of the scaler (128 words, ending at routine - 0x102) from the last
; line backwards, summing until the sum exceeds the value; returns the line index (at most 0x7f).
L_00046b9c:
    enter 0, 0
    push edi
    push ebx
    mov edi, dword ptr [ebp + 8]
    sub edi, 0x204
    add edi, 0x102
    mov eax, 0
    mov ebx, 0x7f
L_00046bbb:
    add ax, word ptr [edi + ebx*2]
    cmp eax, dword ptr [ebp + 0xc]
    jg short L_00046bc7
    dec ebx
    jge short L_00046bbb
L_00046bc7:
    inc ebx
    cmp ebx, 0x7f
    jl short L_00046bd2
    mov ebx, 0x7f
L_00046bd2:
    db 08bh, 0c3h    ; mov eax, ebx (WASM encodes it differently)
    pop ebx
    pop edi
    leave
    ret
; Scaled sprite helper: the counterpart that searches from the first line forwards: returns the index of the first
; line whose cumulative length exceeds the value (stack args: scaler routine, value; result at most 0x80).
L_00046bd8:
    enter 0, 0
    push edi
    push ebx
    mov edi, dword ptr [ebp + 8]
    sub edi, 0x204
    add edi, 0x102
    mov eax, 0
    mov ebx, 0
L_00046bf7:
    add ax, word ptr [edi + ebx*2]
    cmp eax, dword ptr [ebp + 0xc]
    jg short L_00046c09
    inc ebx
    cmp ebx, 0x80
    jl short L_00046bf7
L_00046c09:
    db 08bh, 0c3h    ; mov eax, ebx (WASM encodes it differently)
    pop ebx
    pop edi
    leave
    ret
    nop
; Scaled sprite helper: truncates the scaler routine from line n on (stack args: scaler routine, n). For lines
; n..127 the first byte of the line code is saved in s_scaler_saved_bytes and replaced by 0xC3 (ret). SELF-
; MODIFYING; undone by the restore routine below.
L_00046c10:
    enter 0, 0
    push esi
    push edi
    push ebx
    mov edi, dword ptr [ebp + 8]
    sub edi, 0x204
    mov esi, dword ptr [ebp + 0xc]
L_00046c23:
    cmp esi, 0x80
    jge short L_00046c3f
    movzx ebx, word ptr [edi + esi*2]
    mov al, byte ptr [edi + ebx]
    mov byte ptr [esi + s_scaler_saved_bytes], al
    mov byte ptr [edi + ebx], 0xc3
    inc esi
    jmp short L_00046c23
L_00046c3f:
    pop ebx
    pop edi
    pop esi
    leave
    ret
; Scaled sprite helper: skips the first n lines of the scaler routine (stack args: scaler routine, n). The first
; word of each of the lines 0..n-1 is saved in s_scaler_saved_words and replaced by a short jump (0xEB, length) over
; the line. SELF-MODIFYING; undone by the restore routine below.
L_00046c44:
    enter 0, 0
    push esi
    push edi
    push ebx
    push ecx
    mov edi, dword ptr [ebp + 8]
    sub edi, 0x204
    mov ebx, 0
L_00046c5a:
    cmp ebx, dword ptr [ebp + 0xc]
    jge short L_00046c89
    movzx ecx, word ptr [edi + ebx*2]
    mov ax, word ptr [edi + ecx]
    mov word ptr [ebx*2 + s_scaler_saved_words], ax
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    inc esi
    mov ax, word ptr [edi + esi*2]
    sub ax, word ptr [edi + ebx*2]
    db 066h, 02dh, 002h, 000h    ; sub ax, 2 (WASM encodes it differently)
    mov byte ptr [edi + ecx], 0xeb
    mov byte ptr [edi + ecx + 1], al
    inc ebx
    jmp short L_00046c5a
L_00046c89:
    pop ecx
    pop ebx
    pop edi
    pop esi
    leave
    ret
    nop
; Scaled sprite helper: undoes the ret patches of the truncation routine (stack args: scaler routine, n): restores
; the saved first bytes of lines 127 down to n.
L_00046c90:
    enter 0, 0
    push ebx
    push esi
    push edi
    mov edi, dword ptr [ebp + 8]
    mov esi, 0x7f
L_00046c9f:
    cmp esi, dword ptr [ebp + 0xc]
    jl short L_00046cb4
    movzx ebx, word ptr [edi + esi*2]
    mov al, byte ptr [esi + s_scaler_saved_bytes]
    mov byte ptr [edi + ebx], al
    dec esi
    jmp short L_00046c9f
L_00046cb4:
    pop edi
    pop esi
    pop ebx
    leave
    ret
    xchg ebx, ebx
    nop
; Scaled sprite helper: undoes the jump patches of the skip routine (stack args: scaler routine, n): restores the
; saved first words of lines n-1 down to 0.
L_00046cbc:
    enter 0, 0
    push ecx
    push ebx
    push esi
    push edi
    mov edi, dword ptr [ebp + 8]
    mov ebx, dword ptr [ebp + 0xc]
    dec ebx
L_00046ccb:
    cmp ebx, 0
    jl short L_00046ce3
    movzx ecx, word ptr [edi + ebx*2]
    mov ax, word ptr [ebx*2 + s_scaler_saved_words]
    mov word ptr [edi + ecx], ax
    dec ebx
    jmp short L_00046ccb
L_00046ce3:
    pop edi
    pop esi
    pop ebx
    pop ecx
    leave
    ret
    xchg ebx, ebx
    nop
; view_draw_scaled_sprite - draws a monster, item or other sprite of the 3D view scaled to its distance.
; Stack args: column (centre screen column), picture id, apparent size (from view_project_point), row offset, bottom
; cut, depth. The size selects the precompiled scaler routine of SINTAB (size >> 3, at most g_sintab_tile_count);
; the picture is fetched with res_get; the sprite is split into runs of screen columns, parts hidden behind nearer
; wall columns (column record height >= depth) are left out, and each visible run is drawn through the scaler with
; the shade of its distance (optionally dithered). The scaler code is patched for the clipped top and bottom lines
; (see the helpers above) and restored afterwards. Caller: view_draw_sprites.
view_draw_scaled_sprite:
    enter 0x20, 0
    pushad
    mov eax, dword ptr [ebp + 0x10]
    shr eax, 3
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [ebp + 0x10]
    and eax, 0xfff8
    shr eax, 1
    mov dword ptr [ebp - 0x20], eax
    mov eax, dword ptr [ebp - 8]
    cmp eax, 0
    jle near ptr L_000472f3
    cmp eax, dword ptr [g_sintab_tile_count]
    jle short L_00046d23
    mov eax, dword ptr [g_sintab_tile_count]
    mov dword ptr [ebp - 8], eax
L_00046d23:
    mov eax, dword ptr [ebp + 0xc]
    cmp eax, 0x117
    jl short L_00046d49
    cmp eax, 0x13b
    jge short L_00046d49
    mov eax, dword ptr [ebp - 8]
    shl eax, 1
    mov dword ptr [s_sprite_row_offset], eax
    shr eax, 3
    add dword ptr [s_sprite_row_offset], eax
    jmp short L_00046d54
L_00046d49:
    mov eax, dword ptr [ebp - 8]
    shr eax, 2
    mov dword ptr [s_sprite_row_offset], eax
L_00046d54:
    shr eax, 1
    sub dword ptr [ebp - 8], eax
    mov ebx, 0
    mov edi, 0
    mov ebx, dword ptr [ebp - 0x20]
    add ebx, dword ptr [ebp + 0x14]
    cmp ebx, dword ptr [g_sintab_shade_max]
    jle short L_00046d7d
    mov eax, 0
    mov dword ptr [s_sprite_shade_word], eax
    jmp short L_00046d8c
L_00046d7d:
    mov edi, dword ptr [g_shade_table]
    movzx eax, word ptr [edi + ebx*2]
    mov dword ptr [s_sprite_shade_word], eax
L_00046d8c:
    mov ebx, dword ptr [ebp - 8]
    cmp eax, 0x808
    jbe short L_00046da2
    mov dword ptr [s_sprite_shade_word], 0x808
    jmp short L_00046da2
L_00046da2:
    mov edi, 0
    shl ebx, 2
    mov dword ptr [ebp - 8], ebx
    mov eax, dword ptr [ebx + g_tile_data_ptr]
    mov dword ptr [s_sprite_scaler_table], eax
    cmp dword ptr [ebp + 0x18], 0
    jne short L_00046e15
    mov eax, dword ptr [s_sprite_row_offset]
    mov edx, 0x100
    sub edx, dword ptr [ebp - 8]
    sar edx, 1
    db 003h, 0c2h    ; add eax, edx (WASM encodes it differently)
    mov edx, dword ptr [ebp - 8]
    shr edx, 3
    db 003h, 0c2h    ; add eax, edx (WASM encodes it differently)
    mov dword ptr [ebp - 0xc], 0x80
    add eax, dword ptr [ebp - 8]
    cmp eax, 0x100
    jle short L_00046dff
    sub eax, 0x100
    push eax
    push dword ptr [s_sprite_scaler_table]
    call L_00046b9c
    add esp, 8
    mov dword ptr [ebp - 0xc], eax
L_00046dff:
    push dword ptr [ebp - 0xc]
    push dword ptr [s_sprite_scaler_table]
    call L_00046c10
    add esp, 8
    jmp near ptr L_00046e94
L_00046e15:
    mov eax, dword ptr [s_sprite_row_offset]
    mov edx, dword ptr [ebp - 8]
    shr edx, 3
    db 003h, 0c2h    ; add eax, edx (WASM encodes it differently)
    mov edx, 0x100
    sub edx, dword ptr [ebp - 8]
    sar edx, 1
    db 003h, 0c2h    ; add eax, edx (WASM encodes it differently)
    cmp eax, 0
    jle near ptr L_000472f3
    mov dword ptr [ebp - 0xc], eax
    mov eax, dword ptr [ebp - 8]
    shl eax, 1
    mov edx, dword ptr [ebp + 0x18]
    mul edx
    add eax, 0x40
    adc edx, 0
    shrd eax, edx, 8
    mov dword ptr [ebp - 8], eax
    sub dword ptr [s_sprite_row_offset], eax
    mov eax, dword ptr [ebp - 0xc]
    sub eax, dword ptr [ebp - 8]
    mov dword ptr [ebp - 0xc], 0xffffffff
    cmp eax, 0
    jge short L_00046e7d
    neg eax
    push eax
    push dword ptr [s_sprite_scaler_table]
    call L_00046bd8
    add esp, 8
    mov dword ptr [ebp - 0xc], eax
L_00046e7d:
    cmp dword ptr [ebp - 0xc], 0
    jl short L_00046e94
    push dword ptr [ebp - 0xc]
    push dword ptr [s_sprite_scaler_table]
    call L_00046c44
    add esp, 8
L_00046e94:
    push 3
    mov eax, dword ptr [ebp + 0xc]
    push eax
    call res_get
    add esp, 8
    add eax, 2
    mov dword ptr [ebp - 4], eax
    sub dword ptr [s_sprite_scaler_table], 0x204
    mov eax, dword ptr [ebp - 4]
    mov dword ptr [s_sprite_column_ptr], eax
    mov edi, dword ptr [ebp - 4]
    movzx eax, word ptr [edi]
    mov dword ptr [ebp - 0x10], eax
    shr eax, 1
    mov dword ptr [ebp - 0x18], eax
    movzx eax, word ptr [edi + 2]
    mov dword ptr [ebp - 0x14], eax
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [s_sprite_run_col], eax
    mov eax, dword ptr [ebp - 0x10]
    shr eax, 1
    dec eax
    sub eax, dword ptr [ebp - 0x14]
    shl eax, 1
    add eax, 0xa
    mov dword ptr [ebp - 0x1c], eax
    jmp near ptr L_00047094
L_00046eed:
    mov eax, dword ptr [ebp - 4]
    mov dword ptr [s_sprite_column_ptr], eax
    mov edi, dword ptr [ebp - 4]
    add edi, dword ptr [ebp - 0x1c]
    movzx eax, word ptr [edi]
    add dword ptr [s_sprite_column_ptr], eax
    add dword ptr [ebp - 0x1c], -2
    mov edi, dword ptr [s_sprite_scaler_table]
    add edi, dword ptr [ebp - 0x18]
    add edi, dword ptr [ebp - 0x18]
    movzx eax, word ptr [edi + 0x102]
    mov dword ptr [s_sprite_run_len], eax
    cmp eax, 0
    je near ptr L_00047094
    cmp eax, 1
    jne short L_00046f6f
    dec dword ptr [s_sprite_run_col]
    mov eax, dword ptr [s_sprite_run_col]
    cmp eax, dword ptr [g_sintab_param1]
    jge near ptr L_00047094
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jge near ptr L_00047094
    push 1
    push dword ptr [ebp - 4]
    call L_00046b14
    add esp, 8
    jmp near ptr L_00047094
L_00046f6f:
    mov eax, dword ptr [s_sprite_run_col]
    cmp eax, dword ptr [g_sintab_param1]
    jg short L_00046f96
    cmp dword ptr [s_sprite_run_len], eax
    jle short L_00046f89
    mov dword ptr [s_sprite_run_len], eax
L_00046f89:
    mov eax, dword ptr [s_sprite_run_len]
    sub dword ptr [s_sprite_run_col], eax
    jmp short L_00046fbe
L_00046f96:
    mov eax, dword ptr [s_sprite_run_len]
    sub dword ptr [s_sprite_run_col], eax
    mov eax, dword ptr [g_sintab_param1]
    sub eax, dword ptr [s_sprite_run_col]
    mov dword ptr [s_sprite_run_len], eax
    cmp dword ptr [s_sprite_run_len], 1
    jl near ptr L_00047094
L_00046fbe:
    mov bh, 0
    mov eax, dword ptr [s_sprite_run_col]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jge short L_00046fdb
    mov bh, 1
L_00046fdb:
    mov bl, 0
    mov eax, dword ptr [s_sprite_run_col]
    add eax, dword ptr [s_sprite_run_len]
    sub eax, 1
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jge short L_00047001
    mov bl, 1
L_00047001:
    cmp bh, 0
    je short L_00047056
    cmp bl, 0
    je short L_0004701a
    push 1
    push dword ptr [ebp - 4]
    call L_00046b14
    add esp, 8
    jmp short L_00047094
L_0004701a:
    mov eax, dword ptr [s_sprite_run_col]
    add eax, dword ptr [s_sprite_run_len]
    sub eax, 1
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
L_00047031:
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jl short L_00047047
    dec dword ptr [s_sprite_run_len]
    sub edi, 0x1c
    jmp short L_00047031
L_00047047:
    push 1
    push dword ptr [ebp - 4]
    call L_00046b14
    add esp, 8
    jmp short L_00047094
L_00047056:
    cmp bl, 0
    je short L_00047094
    mov eax, dword ptr [s_sprite_run_col]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
L_00047069:
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jl short L_00047085
    inc dword ptr [s_sprite_run_col]
    dec dword ptr [s_sprite_run_len]
    add edi, 0x1c
    jmp short L_00047069
L_00047085:
    push 1
    push dword ptr [ebp - 4]
    call L_00046b14
    add esp, 8
    jmp short L_000470ae
L_00047094:
    mov eax, dword ptr [ebp - 0x18]
    dec eax
    mov dword ptr [ebp - 0x18], eax
    cmp eax, dword ptr [ebp - 0x14]
    jl short L_000470ae
    cmp dword ptr [s_sprite_run_col], 0
    jle short L_000470ae
    jmp near ptr L_00046eed
L_000470ae:
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [s_sprite_run_col], eax
    mov edi, dword ptr [ebp - 4]
    movzx eax, word ptr [edi + 4]
    inc eax
    mov dword ptr [ebp - 0x14], eax
    movzx ebx, word ptr [edi + 2]
    mov eax, dword ptr [ebp - 0x10]
    shr eax, 1
    dec eax
    db 03bh, 0d8h    ; cmp ebx, eax (WASM encodes it differently)
    jge short L_000470e1
    mov dword ptr [ebp - 0x18], eax
    inc eax
    sub ax, word ptr [edi + 2]
    shl eax, 1
    add eax, 0xa
    mov dword ptr [ebp - 0x1c], eax
    jmp short L_000470f0
L_000470e1:
    movzx eax, word ptr [edi + 2]
    dec eax
    mov dword ptr [ebp - 0x18], eax
    mov dword ptr [ebp - 0x1c], 0xa
L_000470f0:
    mov dword ptr [s_sprite_run_len], 0
    jmp near ptr L_0004729b
L_000470ff:
    mov eax, dword ptr [ebp - 4]
    mov dword ptr [s_sprite_column_ptr], eax
    mov edi, dword ptr [ebp - 4]
    add edi, dword ptr [ebp - 0x1c]
    movzx eax, word ptr [edi]
    add dword ptr [s_sprite_column_ptr], eax
    add dword ptr [ebp - 0x1c], 2
    mov edi, dword ptr [s_sprite_scaler_table]
    add edi, dword ptr [ebp - 0x18]
    add edi, dword ptr [ebp - 0x18]
    movzx eax, word ptr [edi + 0x102]
    mov dword ptr [s_sprite_run_len], eax
    cmp eax, 0
    je near ptr L_0004729b
    cmp eax, 1
    jne short L_00047178
    mov eax, dword ptr [s_sprite_run_col]
    cmp eax, 0
    jl near ptr L_0004729b
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jge near ptr L_0004729b
    push 1
    push dword ptr [ebp - 4]
    call L_00046b14
    add esp, 8
    jmp near ptr L_0004729b
L_00047178:
    mov eax, dword ptr [s_sprite_run_col]
    cmp eax, 0
    jge short L_000471a4
    neg eax
    cmp eax, dword ptr [s_sprite_run_len]
    jge near ptr L_0004729b
    neg eax
    add dword ptr [s_sprite_run_len], eax
    mov dword ptr [s_sprite_run_col], 0
    jmp short L_000471c7
L_000471a4:
    mov eax, dword ptr [s_sprite_run_col]
    add eax, dword ptr [s_sprite_run_len]
    cmp eax, dword ptr [g_sintab_param1]
    jle short L_000471c7
    mov eax, dword ptr [g_sintab_param1]
    sub eax, dword ptr [s_sprite_run_col]
    mov dword ptr [s_sprite_run_len], eax
L_000471c7:
    mov bh, 0
    mov eax, dword ptr [s_sprite_run_col]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jge short L_000471e4
    mov bh, 1
L_000471e4:
    mov bl, 0
    mov eax, dword ptr [s_sprite_run_col]
    add eax, dword ptr [s_sprite_run_len]
    sub eax, 1
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jge short L_0004720a
    mov bl, 1
L_0004720a:
    cmp bh, 0
    je short L_0004725f
    cmp bl, 0
    je short L_00047223
    push 1
    push dword ptr [ebp - 4]
    call L_00046b14
    add esp, 8
    jmp short L_0004729b
L_00047223:
    mov eax, dword ptr [s_sprite_run_col]
    add eax, dword ptr [s_sprite_run_len]
    sub eax, 1
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
L_0004723a:
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jl short L_00047250
    dec dword ptr [s_sprite_run_len]
    sub edi, 0x1c
    jmp short L_0004723a
L_00047250:
    push 1
    push dword ptr [ebp - 4]
    call L_00046b14
    add esp, 8
    jmp short L_0004729b
L_0004725f:
    cmp bl, 0
    je short L_0004729b
    mov eax, dword ptr [s_sprite_run_col]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
L_00047272:
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [ebp + 0x1c]
    jl short L_0004728e
    inc dword ptr [s_sprite_run_col]
    dec dword ptr [s_sprite_run_len]
    add edi, 0x1c
    jmp short L_00047272
L_0004728e:
    push 1
    push dword ptr [ebp - 4]
    call L_00046b14
    add esp, 8
L_0004729b:
    mov eax, dword ptr [ebp - 0x18]
    inc eax
    mov dword ptr [ebp - 0x18], eax
    cmp eax, dword ptr [ebp - 0x14]
    jge short L_000472c3
    mov eax, dword ptr [s_sprite_run_col]
    add eax, dword ptr [s_sprite_run_len]
    mov dword ptr [s_sprite_run_col], eax
    cmp eax, dword ptr [g_sintab_param1]
    jl near ptr L_000470ff
L_000472c3:
    cmp dword ptr [ebp + 0x18], 0
    jne short L_000472dc
    push dword ptr [ebp - 0xc]
    push dword ptr [s_sprite_scaler_table]
    call L_00046c90
    add esp, 8
    jmp short L_000472f3
L_000472dc:
    cmp dword ptr [ebp - 0xc], 0
    jl short L_000472f3
    push dword ptr [ebp - 0xc]
    push dword ptr [s_sprite_scaler_table]
    call L_00046cbc
    add esp, 8
L_000472f3:
    popad
    leave
    ret
; @modular CODE2
_TEXT ends
end
