; @fragment CODE2:a42620:1
; a42620.asm - CODE.2 assembler module: the ray caster and the wall column drawer of the first-person 3D view (4945
; bytes of code).
; Entry points: view_cast and view_draw_walls (called from world_step_and_render), view_pick_wall_point (called from
; interact_click, hit test for mouse clicks in the view), pf_video_set_plane_mask (called by the scaled sprite
; drawer of a45680.asm).
; Data flow: view_cast fills g_view_columns, one 0x1c-byte record per screen column (dwords: +4 and +8 texture ids,
; 0x93 = nothing hit; +0xc flag, 1 = see-through; +0x10 position along the wall; +0x14 map cell; +0x18 shade; the
; wall height comes from view_hit_column_height); view_draw_walls turns the records into pixels with the precompiled
; column scaler code that SINTAB.DAT provides (g_sintab_*, called through a pointer). The cells the rays cross are
; left in the bit set g_view_cast_cells (castcell.asm; view_cast clears the bits of all map cells first); the game
; sets bit 6 "in view" and bit 10 "seen" of those cells in its map from it (step 3.7 of docs/REFACTOR.md 6.4: the
; original wrote both bits into g_level_map here; level_apply_view_cells, src/game/level/viewmark.c).
; The door state and the wall object facing of a cell are asked of the game through the engine's scene hooks
; (view_scene_door_state / view_scene_object_facing, src/engine/view/scenehk.c; step 3.13: the original called
; level_door_open_state / level_cell_object_facing by name).
; Ray positions are 32-bit fixed point with 16 fractional bits (the high word is the map cell); the facing is in
; degrees (0..359) and the sine table g_sintab_block_a has one entry per degree.
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
extrn view_scene_door_state:near
extrn view_scene_object_facing:near
extrn res_get:near
extrn fixed_mul_trig:near
extrn fixed_mul_frac:near
extrn view_hit_column_height:near
extrn g_pad_0005bf34:byte
extrn g_vars:byte
g_party_facing equ g_vars+000004h        ; state member g_vars.party_facing (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_sintab_block_a:byte
extrn g_sintab_block_b:byte
extrn g_sintab_param1:byte
extrn g_sintab_param5:byte
extrn g_view_scratch_c6f4:byte
extrn g_sintab_shade_max:byte
extrn g_sintab_tile_count:byte
extrn g_sintab_table_400:byte
extrn g_doors_moving:byte
extrn g_vmode:byte
g_gfx_draw_page equ g_vmode+000011h        ; state member g_vmode.draw_page (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_view:byte
g_view_scale_table equ g_view+000000h        ; state member g_view.scale_table (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_view_columns equ g_view+000400h        ; state member g_view.columns (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_tile_data_ptr equ g_game+0019c8h        ; state member g_game.tile_data_ptr (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_game:byte
g_level_map equ g_game+0022c8h        ; state member g_game.level_map (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_view_cast_cells:byte
extrn g_world:byte
g_ray_max_depth equ g_world+000000h        ; state member g_world.ray_max_depth (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_aux_x equ g_world+0026c4h        ; state member g_world.ray_aux_x (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_aux_y equ g_world+0026c8h        ; state member g_world.ray_aux_y (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_party_x equ g_world+0033b0h        ; state member g_world.party_x (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_party_y equ g_world+0033b4h        ; state member g_world.party_y (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_camera:byte
g_ray_column_base equ g_camera+000004h        ; state member g_camera.ray_column_base (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_x equ g_camera+000008h        ; state member g_camera.ray_x (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_origin_y equ g_camera+00000ch        ; state member g_camera.ray_origin_y (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_y equ g_camera+000010h        ; state member g_camera.ray_y (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_origin_x equ g_camera+000014h        ; state member g_camera.ray_origin_x (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_view_cos equ g_camera+000018h        ; state member g_camera.view_cos (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_view_sin equ g_camera+00001ch        ; state member g_camera.view_sin (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_step_a equ g_camera+000020h        ; state member g_camera.ray_step_a (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_step_b equ g_camera+000024h        ; state member g_camera.ray_step_b (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_step_c equ g_camera+000028h        ; state member g_camera.ray_step_c (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_view_scale equ g_camera+00002ch        ; state member g_camera.view_scale (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_aux_offset equ g_camera+000030h        ; state member g_camera.ray_aux_offset (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_world_data:byte
g_level_header equ g_world_data+000004h        ; state member g_world_data.level_header (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_shade_table equ g_world_data+0002b0h        ; state member g_world_data.shade_table (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_sintab_block_a_part:byte
_DATA segment dword public use32 'DATA'
s_wall_pass label byte
    db 000h, 000h, 000h, 000h    ; 0005fcd0  ....
s_hit_see_through label byte
    db 000h, 000h, 000h, 000h    ; 0005fcd4  ....
s_cast_unused_a label byte
    db 000h, 000h, 000h, 000h    ; 0005fcd8  ....
s_cast_cell_index label byte
    db 000h, 000h, 000h, 000h    ; 0005fcdc  ....
s_door_edge_lo label byte
    db 0ffh, 0ffh, 0ffh, 0ffh    ; 0005fce0  ....
s_door_edge_hi label byte
    db 0ffh, 0ffh, 0ffh, 0ffh    ; 0005fce4  ....
s_door_cache_cell label byte
    db 0ffh, 0ffh, 0ffh, 0ffh    ; 0005fce8  ....
s_cast_unused_b label byte
    db 0ffh, 0ffh, 0ffh, 0ffh, 0ffh, 0ffh    ; 0005fcec  ......
s_run_shade_val label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 0005fcf2  ........
public g_view_far_shade
g_view_far_shade label byte
    db 000h, 000h    ; 0005fcfa  ..
s_cast_last_x label byte
    db 000h, 000h, 000h, 000h    ; 0005fcfc  ....
s_cast_last_y label byte
    db 000h, 000h, 000h, 000h    ; 0005fd00  ....
s_cast_last_facing label byte
    db 0ffh, 0ffh, 0ffh, 0ffh    ; 0005fd04  ....
public g_see_illusions_count
g_see_illusions_count label byte
    db 000h, 000h, 000h, 000h    ; 0005fd08  ....
s_map_cell_count label byte
    db 000h, 000h, 000h, 000h    ; 0005fd0c  ....
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public view_cast
public view_draw_walls
public view_pick_wall_point
public pf_video_set_plane_mask
; Local helper: calls a routine of the precompiled scaler code. Stack args: routine pointer, dst (edi), count (ecx);
; esi = g_ray_column_base is loaded for it.
L_00042620:
    enter 0, 0
    push esi
    push edi
    push ecx
    mov edi, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [g_ray_column_base]
    call dword ptr [ebp + 8]
    pop ecx
    pop edi
    pop esi
    leave
    ret
    nop
; Local helper of view_draw_walls: draws one run of identical wall columns. The run is described by
; g_view_scratch_c6f4 (+0 pass, +4 first column, +0xc texture id) and by the record of its first column in
; g_view_columns. It computes the screen address (page base + column / 4 + the sintab offset), the pair of shade
; values for the wall height from the shade table (clamped, swapped for odd columns, darkened by s_run_shade_val;
; far shade g_view_far_shade for ids outside 0x242..0x24d), and then calls the precompiled scaler routines of SINTAB
; through the thunk above for the wall strip, and in the second pass (s_wall_pass != 0) also for the layer above and
; below it. Does nothing for the "no wall" id 0x93.
L_0004263c:
    enter 0x2c, 0
    push ebx
    push esi
    push edi
    cmp dword ptr [g_view_scratch_c6f4 + 0ch], 0x93
    je near ptr L_0004294d
    mov eax, 0x800
    movzx edx, byte ptr [g_gfx_draw_page]
    mul edx
    add eax, 0xa000
    shl eax, 4
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [g_view_scratch_c6f4 + 04h]
    mov edx, 0x1c
    mul edx
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov ebx, dword ptr [ebx + g_view_columns]
    and ebx, 0xfff8
    shr ebx, 1
    mov dword ptr [ebp - 0x14], ebx
    mov edi, dword ptr [g_shade_table]
    movzx eax, word ptr [edi]
    cmp dword ptr [g_view_scratch_c6f4 + 0ch], 0x242
    jl short L_000426ac
    cmp dword ptr [g_view_scratch_c6f4 + 0ch], 0x24d
    jle short L_000426e7
L_000426ac:
    movzx eax, word ptr [g_view_far_shade]
    cmp ebx, dword ptr [g_sintab_shade_max]
    jg short L_000426d9
    push ebx
    movzx eax, word ptr [edi + ebx*2]
    mov ebx, dword ptr [s_run_shade_val]
    db 08ah, 0fbh    ; mov bh, bl (WASM encodes it differently)
    db 066h, 02bh, 0c3h    ; sub ax, bx (WASM encodes it differently)
    cmp ah, 0
    jge short L_000426d2
    mov ah, 0
L_000426d2:
    cmp al, 0
    jge short L_000426d8
    mov al, 0
L_000426d8:
    pop ebx
L_000426d9:
    test dword ptr [g_view_scratch_c6f4 + 04h], 1
    je short L_000426e7
    db 086h, 0e0h    ; xchg al, ah (WASM encodes it differently)
L_000426e7:
    mov dword ptr [ebp - 0x10], eax
    cmp eax, 0x808
    jbe short L_000426f9
    mov eax, 0x808
    mov dword ptr [ebp - 0x10], eax
L_000426f9:
    and ebx, 0xfffc
    mov eax, dword ptr [ebx + g_tile_data_ptr]
    mov dword ptr [ebp - 4], eax
    mov dword ptr [ebp - 0x1c], eax
    mov eax, dword ptr [g_view_scratch_c6f4 + 04h]
    shr eax, 2
    add eax, dword ptr [g_sintab_param5]
    add dword ptr [ebp - 8], eax
    mov eax, dword ptr [g_view_scratch_c6f4 + 04h]
    and eax, 3
    shl eax, 3
    add eax, dword ptr [g_view_scratch_c6f4]
    mov dword ptr [ebp - 0x18], eax
    cmp dword ptr [s_wall_pass], 0
    je near ptr L_0004285b
    mov eax, dword ptr [ebp - 0x14]
    shr eax, 3
    add eax, 0x80
    mov dword ptr [ebp - 0x28], eax
    mov edx, dword ptr [ebp - 0x14]
    shr edx, 1
    db 02bh, 0c2h    ; sub eax, edx (WASM encodes it differently)
    jle near ptr L_0004294d
    mov eax, dword ptr [ebp - 0x14]
    movsx edx, byte ptr [g_level_header+9]
    mul edx
    add eax, 0x40
    adc edx, 0
    mov ebx, 0x80
    idiv ebx
    mov dword ptr [ebp - 0x2c], eax
    mov eax, dword ptr [ebp - 8]
    mov dword ptr [ebp - 0x24], eax
    mov eax, dword ptr [ebp - 0x2c]
    mov edx, 0x50
    mul edx
    sub dword ptr [ebp - 0x24], eax
    mov eax, dword ptr [ebp - 0x28]
    mov ebx, dword ptr [ebp - 0x14]
    shr ebx, 1
    db 02bh, 0c3h    ; sub eax, ebx (WASM encodes it differently)
    sub eax, dword ptr [ebp - 0x2c]
    cmp eax, 0
    jge short L_000427a1
    add dword ptr [ebp - 0x2c], eax
    mov eax, 0
L_000427a1:
    sub dword ptr [ebp - 0x1c], 0x204
    mov edi, dword ptr [ebp - 0x1c]
    movsx ebx, byte ptr [g_level_header+9]
    inc ebx
    movzx ebx, word ptr [edi + ebx*2]
    mov al, byte ptr [edi + ebx]
    push eax
    mov byte ptr [edi + ebx], 0xc3
    push dword ptr [ebp - 0x2c]
    push dword ptr [ebp - 0x1c]
    call L_000437c8
    add esp, 8
    add eax, dword ptr [ebp - 0x1c]
    mov dword ptr [ebp - 0x20], eax
    mov esi, dword ptr [ebp - 0x18]
    mov ah, byte ptr [esi + g_sintab_block_a_part + 04h]
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    push dword ptr [ebp - 0x10]
    push dword ptr [ebp - 0x24]
    push dword ptr [ebp - 0x20]
    call L_00042620
    add esp, 0xc
    inc dword ptr [ebp - 0x24]
    mov ah, byte ptr [esi + g_sintab_block_a_part + 024h]
    cmp ah, 0
    je short L_0004281c
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    push dword ptr [ebp - 0x10]
    push dword ptr [ebp - 0x24]
    push dword ptr [ebp - 0x20]
    call L_00042620
    add esp, 0xc
L_0004281c:
    inc dword ptr [ebp - 0x24]
    mov ah, byte ptr [esi + g_sintab_block_a_part + 044h]
    cmp ah, 0
    je short L_00042843
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    push dword ptr [ebp - 0x10]
    push dword ptr [ebp - 0x24]
    push dword ptr [ebp - 0x20]
    call L_00042620
    add esp, 0xc
L_00042843:
    mov edi, dword ptr [ebp - 0x1c]
    movsx ebx, byte ptr [g_level_header+9]
    inc ebx
    movzx ebx, word ptr [edi + ebx*2]
    pop eax
    mov byte ptr [edi + ebx], al
    jmp near ptr L_0004294d
L_0004285b:
    mov esi, dword ptr [ebp - 0x18]
    mov ah, byte ptr [esi + g_sintab_block_a_part + 04h]
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    mov eax, dword ptr [ebp - 0x14]
    cmp eax, dword ptr [g_sintab_shade_max]
    jle short L_000428ee
    push dword ptr [ebp - 8]
    push dword ptr [g_ray_column_base]
    push dword ptr [ebp - 0x14]
    push dword ptr [ebp - 0x10]
    call L_000438c8
    add esp, 0x10
    inc dword ptr [ebp - 8]
    mov ah, byte ptr [esi + g_sintab_block_a_part + 024h]
    cmp ah, 0
    je short L_000428bb
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    push dword ptr [ebp - 8]
    push dword ptr [g_ray_column_base]
    push dword ptr [ebp - 0x14]
    push dword ptr [ebp - 0x10]
    call L_000438c8
    add esp, 0x10
L_000428bb:
    inc dword ptr [ebp - 8]
    mov ah, byte ptr [esi + g_sintab_block_a_part + 044h]
    cmp ah, 0
    je near ptr L_0004294d
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    push dword ptr [ebp - 8]
    push dword ptr [g_ray_column_base]
    push dword ptr [ebp - 0x14]
    push dword ptr [ebp - 0x10]
    call L_000438c8
    add esp, 0x10
    jmp short L_0004294d
L_000428ee:
    push dword ptr [ebp - 0x10]
    push dword ptr [ebp - 8]
    push dword ptr [ebp - 4]
    call L_00042620
    add esp, 0xc
    inc dword ptr [ebp - 8]
    mov ah, byte ptr [esi + g_sintab_block_a_part + 024h]
    cmp ah, 0
    je short L_00042926
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    push dword ptr [ebp - 0x10]
    push dword ptr [ebp - 8]
    push dword ptr [ebp - 4]
    call L_00042620
    add esp, 0xc
L_00042926:
    inc dword ptr [ebp - 8]
    mov ah, byte ptr [esi + g_sintab_block_a_part + 044h]
    org 051ah
    mov byte ptr [L_00042c1a], 0x8d
    mov byte ptr [L_00042d04], 0x8d
    db 08bh, 0deh    ; mov ebx, esi (WASM encodes it differently)
    sub ebx, 0xa8c
    mov eax, dword ptr [edi + ebx*4]
    mov dword ptr [g_ray_step_c], eax
    mov ebx, 0xe0f
    db 02bh, 0deh    ; sub ebx, esi (WASM encodes it differently)
    mov eax, dword ptr [edi + ebx*4]
    mov dword ptr [g_ray_step_a], eax
    push dword ptr [g_view_scratch_c6f4 + 01ch]
    push dword ptr [g_view_scratch_c6f4 + 014h]
    jmp short L_00042b80
L_00042b75:
    sub esi, 0xe10
    jmp near ptr L_00042a19
L_00042b80:
    push dword ptr [g_ray_step_c]
    call fixed_mul_frac
    add esp, 8
    add eax, dword ptr [g_ray_origin_y]
    mov dword ptr [g_ray_y], eax
    movsx ecx, word ptr [g_ray_y+2]
    push dword ptr [g_ray_step_a]
    call fixed_mul_frac
    add esp, 8
    add eax, dword ptr [g_ray_origin_x]
    mov dword ptr [g_ray_x], eax
    movsx ebx, word ptr [g_ray_x+2]
    mov eax, dword ptr [g_view_scratch_c6f4 + 030h]
    shl eax, 0x10
    add eax, dword ptr [g_ray_aux_offset]
    mov dword ptr [g_ray_aux_x], eax
    mov eax, dword ptr [g_view_scratch_c6f4 + 02ch]
    shl eax, 0x10
    add eax, dword ptr [g_ray_step_b]
    mov dword ptr [g_ray_aux_y], eax
    movsx eax, word ptr [g_ray_aux_x+2]
    movsx edx, word ptr [g_level_header+1]
    mul edx
    db 003h, 0c3h    ; add eax, ebx (WASM encodes it differently)
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    shl esi, 1
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    movsx edx, word ptr [g_level_header+1]
    mul edx
    add ax, word ptr [g_ray_aux_y+2]
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    shl edi, 1
L_00042c12:
    cmp bx, word ptr [g_ray_aux_y+2]
    db 00fh
L_00042c1a:
    db 08eh, 0eah, 000h, 000h, 000h
L_00042c1f:
    shr esi, 1
    mov dword ptr [s_cast_cell_index], esi
    cmp esi, dword ptr [s_map_cell_count]
    jb short L_00042c39
    call L_00042f4c
    jmp near ptr L_000429b2
L_00042c39:
    shl esi, 1
    test word ptr [esi + g_level_map], 0x3f
    jne short L_00042c89
L_00042c46:
    call L_cast_mark_cell    ; step 3.7: was or word ptr [esi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
L_00042c4f:
    mov eax, dword ptr [g_ray_aux_offset]
    add dword ptr [g_ray_aux_x], eax
    mov eax, dword ptr [g_ray_step_a]
    add dword ptr [g_ray_x], eax
    movsx ebx, word ptr [g_ray_x+2]
    movsx eax, word ptr [g_ray_aux_x+2]
    movsx edx, word ptr [g_level_header+1]
    mul edx
    db 003h, 0c3h    ; add eax, ebx (WASM encodes it differently)
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    shl esi, 1
    mov dword ptr [s_cast_cell_index], eax
    jmp short L_00042c12
L_00042c89:
    test dword ptr [g_see_illusions_count], 0xffffffff
    je short L_00042ca0
    test word ptr [esi + g_level_map], 0x800
    jne short L_00042c46
L_00042ca0:
    call L_cast_mark_cell    ; step 3.7: was or word ptr [esi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
    movzx eax, word ptr [esi + g_level_map]
    push eax
    and eax, 0x200
    shr eax, 9
    mov dword ptr [s_hit_see_through], eax
    pop eax
    and eax, 0x3f
    mov dword ptr [g_view_scratch_c6f4 + 0ch], eax
    test word ptr [esi + g_level_map], 0x80
    jne near ptr L_00042de6
    mov eax, dword ptr [g_ray_aux_x]
    mov ax, 0
    mov dword ptr [g_ray_y], eax
    mov word ptr [g_ray_aux_y+2], bx
    call L_00042f8c
    movsx ecx, word ptr [g_ray_y+2]
    jmp near ptr L_000429b2
L_00042cfc:
    cmp cx, word ptr [g_ray_aux_x+2]
    db 00fh
L_00042d04:
    db 08eh, 016h, 0ffh, 0ffh, 0ffh
L_00042d09:
    shr edi, 1
    mov dword ptr [s_cast_cell_index], edi
    cmp edi, dword ptr [s_map_cell_count]
    org 04c1h
    mov byte ptr [L_00042c1a], 0x8d
    mov byte ptr [L_00042d04], 0x8e
    org 0463h
    mov byte ptr [L_00042c1a], 0x8e
    mov byte ptr [L_00042d04], 0x8e
    org 040dh
    mov byte ptr [L_00042c1a], 0x8e
    mov byte ptr [L_00042d04], 0x8d
    org 04cfh
    mov ebx, 0xa8b
    db 02bh, 0deh    ; sub ebx, esi (WASM encodes it differently)
    mov eax, dword ptr [edi + ebx*4]
    neg eax
    mov dword ptr [g_ray_step_c], eax
    db 08bh, 0deh    ; mov ebx, esi (WASM encodes it differently)
    sub ebx, 0x708
    mov eax, dword ptr [edi + ebx*4]
    mov dword ptr [g_ray_step_a], eax
    push dword ptr [g_view_scratch_c6f4 + 018h]
    push dword ptr [g_view_scratch_c6f4 + 014h]
    jmp short L_00042b80
L_00042b1e:
    cmp esi, 0xe10
    jge short L_00042b75
L_00042b26:
    mov dword ptr [g_ray_aux_offset], 0x10000
    mov dword ptr [g_ray_step_b], 0x10000
    org 0471h
    db 08bh, 0deh    ; mov ebx, esi (WASM encodes it differently)
    sub ebx, 0x384
    mov eax, dword ptr [edi + ebx*4]
    neg eax
    mov dword ptr [g_ray_step_c], eax
    mov ebx, 0x707
    db 02bh, 0deh    ; sub ebx, esi (WASM encodes it differently)
    mov eax, dword ptr [edi + ebx*4]
    neg eax
    mov dword ptr [g_ray_step_a], eax
    push dword ptr [g_view_scratch_c6f4 + 018h]
    push dword ptr [g_view_scratch_c6f4 + 010h]
    jmp near ptr L_00042b80
L_00042ac5:
    cmp esi, 0xa8c
    jge short L_00042b1e
    mov dword ptr [g_ray_aux_offset], 0xffff0000
    mov dword ptr [g_ray_step_b], 0x10000
    org 041bh
    mov ebx, 0x383
    db 02bh, 0deh    ; sub ebx, esi (WASM encodes it differently)
    mov eax, dword ptr [edi + ebx*4]
    mov dword ptr [g_ray_step_c], eax
    db 08bh, 0deh    ; mov ebx, esi (WASM encodes it differently)
    mov eax, dword ptr [edi + ebx*4]
    neg eax
    mov dword ptr [g_ray_step_a], eax
    push dword ptr [g_view_scratch_c6f4 + 01ch]
    push dword ptr [g_view_scratch_c6f4 + 010h]
    jmp near ptr L_00042b80
L_00042a67:
    cmp esi, 0x708
    jge short L_00042ac5
    mov dword ptr [g_ray_aux_offset], 0xffff0000
    mov dword ptr [g_ray_step_b], 0xffff0000
    org 030fh
    cmp ah, 0
    je short L_0004294d
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    push dword ptr [ebp - 0x10]
    push dword ptr [ebp - 8]
    push dword ptr [ebp - 4]
    call L_00042620
    add esp, 0xc
L_0004294d:
    pop edi
    pop esi
    pop ebx
    leave
    ret
    xchg ebx, ebx
; Local helper of view_cast: the ray caster proper. Resets the door cache. If no door is moving and the party
; position and facing are unchanged since the previous call (s_cast_last_*) the column records of the last frame are
; still valid and it returns at once. Otherwise it loops over all screen columns (index g_view_scratch_c6f4 + 8),
; sets up the ray direction for each, steps the ray cell by cell along x or y (the two grid-line hit routines below)
; until a wall, a door or the maximum depth g_ray_max_depth is reached, and leaves the hit in the column record.
L_00042954:
    enter 0, 0
    mov dword ptr [s_door_cache_cell], 0xffffffff
    mov dword ptr [s_cast_unused_b], 0xffffffff
    cmp dword ptr [g_doors_moving], 0
    jne short L_0004299c
    mov eax, dword ptr [g_party_facing]
    cmp dword ptr [s_cast_last_facing], eax
    jne short L_0004299c
    mov eax, dword ptr [s_cast_last_x]
    cmp dword ptr [g_party_x], eax
    jne short L_0004299c
    mov eax, dword ptr [s_cast_last_y]
    cmp dword ptr [g_party_y], eax
    je short L_000429a6
L_0004299c:
    push ebx
    push ecx
    push esi
    push edi
    jmp short L_000429a8
L_000429a2:
    pop edi
    pop esi
    pop ecx
    pop ebx
L_000429a6:
    leave
    ret
L_000429a8:
    mov dword ptr [g_view_scratch_c6f4 + 08h], 0xffffffff
L_000429b2:
    inc dword ptr [g_view_scratch_c6f4 + 08h]
    mov eax, dword ptr [g_view_scratch_c6f4 + 08h]
    cmp dword ptr [g_sintab_param1], eax
    jbe short L_000429a2
    mov ebx, dword ptr [g_view_scratch_c6f4 + 08h]
    mov esi, 0
    mov esi, dword ptr [ebx*4 + g_sintab_table_400]
    add esi, dword ptr [g_view_scratch_c6f4 + 020h]
    mov edi, 0
    mov ebx, 0
    mov edi, dword ptr [g_sintab_block_b]
    mov dword ptr [s_hit_see_through], 0
    mov dword ptr [s_cast_unused_a], 0
    cmp esi, 0
    jge short L_00042a11
    add esi, 0xe10
    jmp near ptr L_00042b26
L_00042a11:
    cmp esi, 0x384
    jge short L_00042a67
L_00042a19:
    mov dword ptr [g_ray_aux_offset], 0x10000
    mov dword ptr [g_ray_step_b], 0xffff0000
    org 06f7h
    jb short L_00042d23
    call L_00042f4c
    jmp near ptr L_000429b2
L_00042d23:
    shl edi, 1
    test word ptr [edi + g_level_map], 0x3f
    jne short L_00042d73
L_00042d30:
    call L_cast_mark_cell    ; step 3.7: was or word ptr [edi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
L_00042d39:
    mov eax, dword ptr [g_ray_step_b]
    add dword ptr [g_ray_aux_y], eax
    mov eax, dword ptr [g_ray_step_c]
    add dword ptr [g_ray_y], eax
    movsx ecx, word ptr [g_ray_y+2]
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    movsx edx, word ptr [g_level_header+1]
    mul edx
    add ax, word ptr [g_ray_aux_y+2]
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    shl edi, 1
    mov dword ptr [s_cast_cell_index], eax
    jmp short L_00042cfc
L_00042d73:
    test dword ptr [g_see_illusions_count], 0xffffffff
    je short L_00042d8a
    test word ptr [edi + g_level_map], 0x800
    jne short L_00042d30
L_00042d8a:
    call L_cast_mark_cell    ; step 3.7: was or word ptr [edi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
    movzx eax, word ptr [edi + g_level_map]
    push eax
    and eax, 0x200
    shr eax, 9
    mov dword ptr [s_hit_see_through], eax
    pop eax
    and eax, 0x3f
    mov dword ptr [g_view_scratch_c6f4 + 0ch], eax
    test word ptr [edi + g_level_map], 0x80
    jne near ptr L_00042e9d
    mov eax, dword ptr [g_ray_aux_y]
    mov ax, 0
    mov dword ptr [g_ray_x], eax
    mov word ptr [g_ray_aux_x+2], cx
    call L_00043124
    movsx ebx, word ptr [g_ray_x+2]
    jmp near ptr L_000429b2
L_00042de6:
    mov eax, dword ptr [g_ray_step_a]
    sar eax, 1
    add eax, dword ptr [g_ray_x]
    ror eax, 0x10
    db 066h, 03bh, 0d8h    ; cmp bx, ax (WASM encodes it differently)
    jne near ptr L_00042c4f
    ror eax, 0x10
    push eax
    mov edx, dword ptr [s_cast_cell_index]
    cmp edx, dword ptr [s_door_cache_cell]
    je short L_00042e49
    push ebx
    push ecx
    push dword ptr [s_cast_cell_index]
    call view_scene_door_state
    add esp, 4
    db 066h, 08bh, 0d8h    ; mov bx, ax (WASM encodes it differently)
    movsx eax, bx
    pop ecx
    pop ebx
    mov dword ptr [s_door_edge_lo], eax
    mov eax, 0xffffffff
    sub eax, dword ptr [s_door_edge_lo]
    inc eax
    mov dword ptr [s_door_edge_hi], eax
    mov eax, dword ptr [s_cast_cell_index]
    mov dword ptr [s_door_cache_cell], eax
L_00042e49:
    pop eax
    db 08bh, 0d0h    ; mov edx, eax (WASM encodes it differently)
    movsx eax, dx
    cmp dword ptr [s_door_edge_lo], 0
    je near ptr L_00042c4f
    cmp eax, dword ptr [s_door_edge_lo]
    jbe short L_00042e71
    cmp eax, dword ptr [s_door_edge_hi]
    jae short L_00042e71
    jmp near ptr L_00042c4f
L_00042e71:
    mov dword ptr [g_ray_x], edx
    mov eax, dword ptr [g_ray_aux_x]
    mov ax, 0x8000
    mov dword ptr [g_ray_y], eax
    call L_000432b4
    movsx ecx, word ptr [g_ray_y+2]
    movsx ebx, word ptr [g_ray_x+2]
    jmp near ptr L_000429b2
L_00042e9d:
    mov eax, dword ptr [g_ray_step_c]
    sar eax, 1
    add eax, dword ptr [g_ray_y]
    ror eax, 0x10
    db 066h, 03bh, 0c8h    ; cmp cx, ax (WASM encodes it differently)
    jne near ptr L_00042d39
    ror eax, 0x10
    push eax
    mov edx, dword ptr [s_cast_cell_index]
    cmp edx, dword ptr [s_door_cache_cell]
    je short L_00042ef6
    push ebx
    push ecx
    push dword ptr [s_cast_cell_index]
    call view_scene_door_state
    add esp, 4
    db 066h, 08bh, 0d8h    ; mov bx, ax (WASM encodes it differently)
    movsx eax, bx
    pop ecx
    pop ebx
    mov dword ptr [s_door_edge_lo], eax
    neg eax
    mov dword ptr [s_door_edge_hi], eax
    mov eax, dword ptr [s_cast_cell_index]
    mov dword ptr [s_door_cache_cell], eax
L_00042ef6:
    pop eax
    db 08bh, 0d0h    ; mov edx, eax (WASM encodes it differently)
    movsx eax, dx
    cmp dword ptr [s_door_edge_lo], 0
    je near ptr L_00042d39
    cmp eax, dword ptr [s_door_edge_lo]
    jbe short L_00042f1e
    cmp eax, dword ptr [s_door_edge_hi]
    jae short L_00042f1e
    jmp near ptr L_00042d39
L_00042f1e:
    mov dword ptr [g_ray_y], edx
    mov eax, dword ptr [g_ray_aux_y]
    mov ax, 0x8000
    mov dword ptr [g_ray_x], eax
    call L_000433bc
    movsx ecx, word ptr [g_ray_y+2]
    movsx ebx, word ptr [g_ray_x+2]
    jmp near ptr L_000429b2
    xchg ebx, ebx
; Local helper: marks the column record of the current column (index g_view_scratch_c6f4 + 8) as "nothing hit": zero
; values and the sentinel texture id 0x93 in both layers.
L_00042f4c:
    push eax
    db 06bh, 005h    ; imul eax, dword ptr [g_view_scratch_c6f4 + 08h], 0x1c (WASM adds the displacement constant to the immediate)
    dd offset g_view_scratch_c6f4 + 08h
    db 01ch
    add eax, offset g_view_columns
    mov dword ptr [eax], 0
    mov dword ptr [eax + 4], 0x93
    mov dword ptr [eax + 8], 0x93
    mov dword ptr [eax + 0xc], 0
    mov dword ptr [eax + 0x10], 0
    mov dword ptr [eax + 0x14], 0
    mov dword ptr [eax + 0x18], 0
    pop eax
    ret
    nop
; Local helper of the ray caster: the ray has crossed a VERTICAL grid line (x step). Computes the position along the
; wall (g_ray_x bits 4..9 or mirrored when the ray runs towards -x), gets the wall height with
; view_hit_column_height, records the cell as crossed (L_cast_mark_cell), extracts the two top
; bits (14, 15) of the cell word (wall kind), and for cells with the special flag 0x100 (a door or illusion at the
; cell) works out the sub-cell door position and visibility; finally fills the column record (texture ids, height,
; cell, shade).
L_00042f8c:
    enter 0x10, 0
    push ebx
    push esi
    push edi
    mov eax, dword ptr [g_ray_x]
    shr eax, 4
    and eax, 0xfc0
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    mov dword ptr [ebp - 4], esi
    cmp dword ptr [g_ray_aux_offset], 0xffff0000
    jne short L_00042fc2
    mov eax, 0xfc0
    db 02bh, 0c6h    ; sub eax, esi (WASM encodes it differently)
    mov dword ptr [ebp - 4], eax
    inc word ptr [g_ray_y+2]
L_00042fc2:
    call view_hit_column_height
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [g_view_scratch_c6f4 + 0ch]
    mov dword ptr [ebp - 0xc], eax
    mov dword ptr [ebp - 0x10], 0
    mov edi, dword ptr [s_cast_cell_index]
    shl edi, 1
    call L_cast_mark_cell    ; step 3.7: was or word ptr [edi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
    movzx eax, word ptr [edi + g_level_map]
    and eax, 0xc000
    shr eax, 0xe
    push eax
    test word ptr [edi + g_level_map], 0x100
    je short L_00043049
    movsx eax, word ptr [g_ray_aux_offset+2]
    movsx edx, word ptr [g_level_header+1]
    mul edx
    shl eax, 1
    db 08bh, 0d7h    ; mov edx, edi (WASM encodes it differently)
    db 02bh, 0f8h    ; sub edi, eax (WASM encodes it differently)
    mov ax, word ptr [g_ray_x+2]
    mov word ptr [g_ray_aux_y+2], ax
    test word ptr [edi + g_level_map], 0x80
    je short L_00043049
    movzx eax, word ptr [edi + g_level_map]
    and eax, 0x3f
    mov dword ptr [ebp - 0xc], eax
    mov dword ptr [ebp - 4], esi
    mov dword ptr [ebp - 0x10], 1
L_00043049:
    mov edi, dword ptr [s_cast_cell_index]
    shl edi, 1
    call L_cast_mark_cell    ; step 3.7: was or word ptr [edi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
    test word ptr [edi + g_level_map], 0x1000
    je short L_00043085
    cmp dword ptr [ebp - 0x10], 0
    jne short L_00043085
    push ebx
    push ecx
    push dword ptr [s_cast_cell_index]
    call view_scene_object_facing
    add esp, 4
    pop ecx
    pop ebx
    and eax, 0xffff
    mov dword ptr [ebp - 0x10], eax
L_00043085:
    mov eax, dword ptr [g_view_scratch_c6f4 + 08h]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    pop eax
    mov dword ptr [esi + g_view_columns+24], eax
    mov eax, dword ptr [ebp - 8]
    mov dword ptr [esi + g_view_columns], eax
    mov eax, dword ptr [ebp - 4]
    mov dword ptr [esi + g_view_columns+16], eax
    mov ebx, dword ptr [ebp - 0xc]
    shl ebx, 1
    movzx eax, word ptr [ebx + g_level_header+394]
    add eax, dword ptr [ebp - 0x10]
    mov dword ptr [esi + g_view_columns+4], eax
    movzx eax, word ptr [ebx + g_level_header+266]
    add eax, dword ptr [ebp - 0x10]
    mov dword ptr [esi + g_view_columns+8], eax
    mov eax, dword ptr [s_hit_see_through]
    mov dword ptr [esi + g_view_columns+12], eax
    mov eax, dword ptr [s_cast_cell_index]
    mov dword ptr [esi + g_view_columns+20], eax
    cmp dword ptr [esi + g_view_columns+8], 0x93
    jne short L_000430fd
    mov dword ptr [g_ray_max_depth], 0
L_000430fd:
    mov eax, dword ptr [esi + g_view_columns]
    cmp eax, dword ptr [g_ray_max_depth]
    jge short L_00043110
    mov dword ptr [g_ray_max_depth], eax
L_00043110:
    cmp eax, dword ptr [g_pad_0005bf34]
    jle short L_0004311d
    mov dword ptr [g_pad_0005bf34], eax
L_0004311d:
    pop edi
    pop esi
    pop ebx
    leave
    ret
    xchg ebx, ebx
; Local helper of the ray caster: the same as the routine above for a ray that has crossed a HORIZONTAL grid line (y
; step).
L_00043124:
    enter 0x10, 0
    push ebx
    push esi
    push edi
    mov eax, dword ptr [g_ray_y]
    shr eax, 4
    and eax, 0xfc0
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    mov dword ptr [ebp - 4], esi
    cmp dword ptr [g_ray_step_b], 0xffff0000
    jne short L_00043152
    inc word ptr [g_ray_x+2]
    jmp short L_0004315c
L_00043152:
    mov eax, 0xfc0
    db 02bh, 0c6h    ; sub eax, esi (WASM encodes it differently)
    mov dword ptr [ebp - 4], eax
L_0004315c:
    call view_hit_column_height
    mov dword ptr [ebp - 8], eax
    mov eax, dword ptr [g_view_scratch_c6f4 + 0ch]
    mov dword ptr [ebp - 0xc], eax
    mov dword ptr [ebp - 0x10], 0
    mov edi, dword ptr [s_cast_cell_index]
    shl edi, 1
    call L_cast_mark_cell    ; step 3.7: was or word ptr [edi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
    movzx eax, word ptr [edi + g_level_map]
    and eax, 0xc000
    shr eax, 0xe
    push eax
    test word ptr [edi + g_level_map], 0x100
    je short L_000431da
    movsx eax, word ptr [g_ray_step_b+2]
    shl eax, 1
    db 08bh, 0d7h    ; mov edx, edi (WASM encodes it differently)
    db 02bh, 0f8h    ; sub edi, eax (WASM encodes it differently)
    mov ax, word ptr [g_ray_y+2]
    mov word ptr [g_ray_aux_x+2], ax
    test word ptr [edi + g_level_map], 0x80
    je short L_000431da
    movzx eax, word ptr [edi + g_level_map]
    and eax, 0x3f
    mov dword ptr [ebp - 0xc], eax
    mov dword ptr [ebp - 4], esi
    mov dword ptr [ebp - 0x10], 1
L_000431da:
    mov edi, dword ptr [s_cast_cell_index]
    shl edi, 1
    call L_cast_mark_cell    ; step 3.7: was or word ptr [edi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
    test word ptr [edi + g_level_map], 0x1000
    je short L_00043216
    cmp dword ptr [ebp - 0x10], 0
    jne short L_00043216
    push ebx
    push ecx
    push dword ptr [s_cast_cell_index]
    call view_scene_object_facing
    add esp, 4
    pop ecx
    pop ebx
    and eax, 0xffff
    mov dword ptr [ebp - 0x10], eax
L_00043216:
    mov eax, dword ptr [g_view_scratch_c6f4 + 08h]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    pop eax
    mov dword ptr [esi + g_view_columns+24], eax
    mov eax, dword ptr [ebp - 8]
    mov dword ptr [esi + g_view_columns], eax
    mov eax, dword ptr [ebp - 4]
    mov dword ptr [esi + g_view_columns+16], eax
    mov ebx, dword ptr [ebp - 0xc]
    shl ebx, 1
    movzx eax, word ptr [ebx + g_level_header+138]
    add eax, dword ptr [ebp - 0x10]
    mov dword ptr [esi + g_view_columns+4], eax
    movzx eax, word ptr [ebx + g_level_header+10]
    add eax, dword ptr [ebp - 0x10]
    mov dword ptr [esi + g_view_columns+8], eax
    mov eax, dword ptr [s_hit_see_through]
    mov dword ptr [esi + g_view_columns+12], eax
    mov eax, dword ptr [s_cast_cell_index]
    mov dword ptr [esi + g_view_columns+20], eax
    cmp dword ptr [esi + g_view_columns+8], 0x93
    jne short L_0004328e
    mov dword ptr [g_ray_max_depth], 0
L_0004328e:
    mov eax, dword ptr [esi + g_view_columns]
    cmp eax, dword ptr [g_ray_max_depth]
    jge short L_000432a1
    mov dword ptr [g_ray_max_depth], eax
L_000432a1:
    cmp eax, dword ptr [g_pad_0005bf34]
    jle short L_000432ae
    mov dword ptr [g_pad_0005bf34], eax
L_000432ae:
    pop edi
    pop esi
    pop ebx
    leave
    ret
    nop
; Local helper of the ray caster: handles a ray that meets a thin door leaf standing inside a cell, seen on a
; vertical grid line (the door edge is offset by s_door_edge_hi). Records the cell as crossed, asks
; view_hit_column_height for the height of the leaf and fills the column record.
L_000432b4:
    enter 0, 0
    push ebx
    push esi
    push edi
    cmp word ptr [g_ray_x], 0x8000
    jb short L_000432df
    mov eax, dword ptr [g_ray_x]
    movzx ebx, word ptr [s_door_edge_hi]
    sub ebx, 0x8000
    db 02bh, 0c3h    ; sub eax, ebx (WASM encodes it differently)
    shr eax, 4
    jmp short L_000432f6
L_000432df:
    mov eax, dword ptr [g_ray_x]
    movzx ebx, word ptr [s_door_edge_hi]
    sub ebx, 0x8000
    db 003h, 0c3h    ; add eax, ebx (WASM encodes it differently)
    shr eax, 4
L_000432f6:
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    and esi, 0xfc0
    mov edi, dword ptr [s_cast_cell_index]
    shl edi, 1
    call L_cast_mark_cell    ; step 3.7: was or word ptr [edi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
    movzx eax, word ptr [edi + g_level_map]
    and eax, 0xc000
    shr eax, 0xe
    push eax
    call view_hit_column_height
    push eax
    mov eax, dword ptr [g_view_scratch_c6f4 + 08h]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    pop eax
    mov dword ptr [edi + g_view_columns], eax
    pop eax
    mov dword ptr [edi + g_view_columns+24], eax
    mov dword ptr [edi + g_view_columns+16], esi
    mov eax, dword ptr [s_hit_see_through]
    mov dword ptr [edi + g_view_columns+12], eax
    mov eax, dword ptr [s_cast_cell_index]
    mov dword ptr [edi + g_view_columns+20], eax
    mov ebx, dword ptr [g_view_scratch_c6f4 + 0ch]
    shl ebx, 1
    movzx eax, word ptr [ebx + g_level_header+138]
    mov dword ptr [edi + g_view_columns+4], eax
    movzx eax, word ptr [ebx + g_level_header+10]
    mov dword ptr [edi + g_view_columns+8], eax
    cmp dword ptr [edi + g_view_columns+8], 0x93
    jne short L_00043395
    mov dword ptr [g_ray_max_depth], 0
L_00043395:
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [g_ray_max_depth]
    jge short L_000433a8
    mov dword ptr [g_ray_max_depth], eax
L_000433a8:
    cmp eax, dword ptr [g_pad_0005bf34]
    jle short L_000433b5
    mov dword ptr [g_pad_0005bf34], eax
L_000433b5:
    pop edi
    pop esi
    pop ebx
    leave
    ret
    xchg ebx, ebx
; Local helper of the ray caster: the same as the routine above for a thin door leaf met on a horizontal grid line
; (y step).
L_000433bc:
    enter 0, 0
    push ebx
    push esi
    push edi
    cmp word ptr [g_ray_y], 0x8000
    jb short L_000433e7
    mov eax, dword ptr [g_ray_y]
    movzx ebx, word ptr [s_door_edge_hi]
    sub ebx, 0x8000
    db 02bh, 0c3h    ; sub eax, ebx (WASM encodes it differently)
    shr eax, 4
    jmp short L_000433fe
L_000433e7:
    mov eax, dword ptr [g_ray_y]
    movzx ebx, word ptr [s_door_edge_hi]
    sub ebx, 0x8000
    db 003h, 0c3h    ; add eax, ebx (WASM encodes it differently)
    shr eax, 4
L_000433fe:
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    and esi, 0xfc0
    mov edi, dword ptr [s_cast_cell_index]
    shl edi, 1
    call L_cast_mark_cell    ; step 3.7: was or word ptr [edi + g_level_map], 0x440 (the same 9 bytes)
    nop
    nop
    nop
    nop
    movzx eax, word ptr [edi + g_level_map]
    and eax, 0xc000
    shr eax, 0xe
    push eax
    call view_hit_column_height
    push eax
    mov eax, dword ptr [g_view_scratch_c6f4 + 08h]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    pop eax
    mov dword ptr [edi + g_view_columns], eax
    pop eax
    mov dword ptr [edi + g_view_columns+24], eax
    mov dword ptr [edi + g_view_columns+16], esi
    mov eax, dword ptr [s_hit_see_through]
    mov dword ptr [edi + g_view_columns+12], eax
    mov eax, dword ptr [s_cast_cell_index]
    mov dword ptr [edi + g_view_columns+20], eax
    mov ebx, dword ptr [g_view_scratch_c6f4 + 0ch]
    shl ebx, 1
    movzx eax, word ptr [ebx + g_level_header+138]
    mov dword ptr [edi + g_view_columns+4], eax
    movzx eax, word ptr [ebx + g_level_header+10]
    mov dword ptr [edi + g_view_columns+8], eax
    cmp dword ptr [edi + g_view_columns+8], 0x93
    jne short L_0004349d
    mov dword ptr [g_ray_max_depth], 0
L_0004349d:
    mov eax, dword ptr [edi + g_view_columns]
    cmp eax, dword ptr [g_ray_max_depth]
    jge short L_000434b0
    mov dword ptr [g_ray_max_depth], eax
L_000434b0:
    cmp eax, dword ptr [g_pad_0005bf34]
    jle short L_000434bd
    mov dword ptr [g_pad_0005bf34], eax
L_000434bd:
    pop edi
    pop esi
    pop ebx
    leave
    ret
    xchg ebx, ebx
; view_cast - casts one ray for every screen column and fills the column records.
; No stack args; reads the party position and facing. Clears the bits of all map cells in g_view_cast_cells (the
; original cleared the "in view" bit 0x40 of the cells in g_level_map), derives the
; camera vectors g_view_cos / g_view_sin from the facing, offsets the ray origin by g_view_scale along the view
; direction (the eye sits behind the party position), stores the origin cell and the sub-cell fractions in
; g_view_scratch_c6f4 and the ray globals, sets the maximum ray depth to 0x800 and runs the caster. Caller:
; world_step_and_render.
view_cast:
    enter 0, 0
    push ebx
    push edi
    push esi
    movzx eax, word ptr [g_level_header+1]
    movzx ebx, word ptr [g_level_header+3]
    imul eax, ebx
    mov dword ptr [s_map_cell_count], eax
    mov ebx, 0
    mov ecx, dword ptr [s_map_cell_count]
L_000434ec:
    btr dword ptr [g_view_cast_cells], ebx    ; step 3.7: was and byte ptr [ebx*2 + g_level_map], 0xbf (the same 8 bytes)
    nop
    inc ebx
    dec ecx
    jne short L_000434ec
    mov eax, dword ptr [g_party_facing]
    mov ebx, 0xa
    mul ebx
    mov dword ptr [g_view_scratch_c6f4 + 020h], eax
    mov edi, dword ptr [g_sintab_block_a]
    mov ebx, dword ptr [g_party_facing]
    mov eax, dword ptr [edi + ebx*4]
    mov dword ptr [g_view_sin], eax
    add ebx, 0x5a
    mov eax, dword ptr [edi + ebx*4]
    mov dword ptr [g_view_cos], eax
    push dword ptr [g_view_cos]
    push dword ptr [g_view_scale]
    call fixed_mul_trig
    add esp, 8
    push eax
    pop ebx
    mov eax, dword ptr [g_party_y]
    db 02bh, 0c3h    ; sub eax, ebx (WASM encodes it differently)
    mov dword ptr [g_ray_origin_y], eax
    and eax, 0xffff
    mov dword ptr [g_view_scratch_c6f4 + 018h], eax
    neg eax
    mov dword ptr [g_view_scratch_c6f4 + 01ch], eax
    push dword ptr [g_view_sin]
    push dword ptr [g_view_scale]
    call fixed_mul_trig
    add esp, 8
    push eax
    pop ebx
    mov eax, dword ptr [g_party_x]
    db 003h, 0c3h    ; add eax, ebx (WASM encodes it differently)
    mov dword ptr [g_ray_origin_x], eax
    and eax, 0xffff
    mov dword ptr [g_view_scratch_c6f4 + 010h], eax
    neg eax
    mov dword ptr [g_view_scratch_c6f4 + 014h], eax
    movsx eax, word ptr [g_ray_origin_y+2]
    mov dword ptr [g_view_scratch_c6f4 + 030h], eax
    movsx eax, word ptr [g_ray_origin_x+2]
    mov dword ptr [g_view_scratch_c6f4 + 02ch], eax
    movsx eax, word ptr [g_party_y+2]
    mov dword ptr [g_view_scratch_c6f4 + 028h], eax
    movsx eax, word ptr [g_party_x+2]
    mov dword ptr [g_view_scratch_c6f4 + 024h], eax
    mov dword ptr [g_view_scratch_c6f4 + 038h], 0xffffffff
    mov dword ptr [g_ray_max_depth], 0x800
    call L_00042954
    pop esi
    pop edi
    pop ebx
    leave
    ret
; view_draw_walls - draws the wall columns of the 3D window from the column records.
; Two passes (s_wall_pass): first the records flagged see-through (wall type 1: gratings, doors with windows) with
; texture id + 4, then all records with texture id + 8. Runs of adjacent columns with the same wall height and
; texture column are drawn together; for every run the texture strip is fetched with res_get and the column scaler
; of SINTAB is called per run. Caller: view_draw_sprites (draws walls before the sprites).
view_draw_walls:
    enter 0, 0
    pushad
    mov esi, offset g_view_columns
    mov edi, 0
    mov dword ptr [s_wall_pass], 1
    mov dword ptr [g_view_scratch_c6f4], 1
    mov dword ptr [g_view_scratch_c6f4 + 04h], 0
    mov dword ptr [s_run_shade_val], 0
L_00043613:
    cmp dword ptr [esi + 0xc], 1
    je short L_00043625
    add esi, 0x1c
    inc edi
    cmp edi, dword ptr [g_sintab_param1]
    jne short L_00043613
L_00043625:
    cmp edi, dword ptr [g_sintab_param1]
    jge near ptr L_000436f7
    mov dword ptr [g_view_scratch_c6f4 + 04h], edi
    mov eax, dword ptr [esi + 0x18]
    mov dword ptr [s_run_shade_val], eax
    mov eax, dword ptr [esi + 4]
    mov dword ptr [g_view_scratch_c6f4 + 0ch], eax
    mov eax, dword ptr [esi + 0x10]
    shl eax, 1
    mov dword ptr [g_ray_column_base], eax
    push 4
    push dword ptr [g_view_scratch_c6f4 + 0ch]
    call res_get
    add esp, 8
    add eax, 2
    add dword ptr [g_ray_column_base], eax
    jmp short L_000436e2
L_0004366c:
    cmp dword ptr [esi + 0xc], 1
    je short L_00043683
    call L_0004263c
    mov dword ptr [g_view_scratch_c6f4], 1
    jmp short L_00043613
L_00043683:
    mov eax, dword ptr [esi]
    cmp eax, dword ptr [esi - 0x1c]
    jne short L_00043692
    mov eax, dword ptr [esi + 0x10]
    cmp eax, dword ptr [esi - 0xc]
    je short L_000436dc
L_00043692:
    call L_0004263c
    mov dword ptr [g_view_scratch_c6f4], 1
    mov dword ptr [g_view_scratch_c6f4 + 04h], edi
    mov eax, dword ptr [esi + 0x18]
    mov dword ptr [s_run_shade_val], eax
    mov eax, dword ptr [esi + 4]
    mov dword ptr [g_view_scratch_c6f4 + 0ch], eax
    push 4
    push dword ptr [g_view_scratch_c6f4 + 0ch]
    call res_get
    add esp, 8
    add eax, 2
    mov dword ptr [g_ray_column_base], eax
    mov eax, dword ptr [esi + 0x10]
    shl eax, 1
    add dword ptr [g_ray_column_base], eax
    jmp short L_000436e2
L_000436dc:
    inc dword ptr [g_view_scratch_c6f4]
L_000436e2:
    inc edi
    add esi, 0x1c
    cmp edi, dword ptr [g_sintab_param1]
    jne near ptr L_0004366c
    call L_0004263c
L_000436f7:
    mov esi, offset g_view_columns
    mov edi, 0
    mov dword ptr [s_wall_pass], 0
    mov dword ptr [g_view_scratch_c6f4], 1
    mov dword ptr [g_view_scratch_c6f4 + 04h], 0
    mov eax, dword ptr [esi + 8]
    mov dword ptr [g_view_scratch_c6f4 + 0ch], eax
    mov eax, dword ptr [esi + 0x18]
    mov dword ptr [s_run_shade_val], eax
    mov eax, dword ptr [esi + 0x10]
    shl eax, 1
    mov dword ptr [g_ray_column_base], eax
    push 4
    push dword ptr [g_view_scratch_c6f4 + 0ch]
    call res_get
    add esp, 8
    add eax, 2
    add dword ptr [g_ray_column_base], eax
    jmp short L_000437b3
L_00043754:
    mov eax, dword ptr [esi]
    cmp eax, dword ptr [esi - 0x1c]
    jne short L_00043763
    mov eax, dword ptr [esi + 0x10]
    cmp eax, dword ptr [esi - 0xc]
    je short L_000437ad
L_00043763:
    call L_0004263c
    mov dword ptr [g_view_scratch_c6f4], 1
    mov dword ptr [g_view_scratch_c6f4 + 04h], edi
    mov eax, dword ptr [esi + 0x18]
    mov dword ptr [s_run_shade_val], eax
    mov eax, dword ptr [esi + 8]
    mov dword ptr [g_view_scratch_c6f4 + 0ch], eax
    push 4
    push dword ptr [g_view_scratch_c6f4 + 0ch]
    call res_get
    add esp, 8
    add eax, 2
    mov dword ptr [g_ray_column_base], eax
    mov eax, dword ptr [esi + 0x10]
    shl eax, 1
    add dword ptr [g_ray_column_base], eax
    jmp short L_000437b3
L_000437ad:
    inc dword ptr [g_view_scratch_c6f4]
L_000437b3:
    inc edi
    add esi, 0x1c
    cmp edi, dword ptr [g_sintab_param1]
    jne short L_00043754
    call L_0004263c
    popad
    leave
    ret
    nop
; Local helper of view_pick_wall_point: looks a value up in a table of word pairs. Stack args: table, value. Sums
; the words at table+0x102+2*i downwards from index g_level_header+9 (wall height class) until the sum reaches the
; value; returns the word of table+2*i in eax (index clamped at 0).
L_000437c8:
    enter 0, 0
    push ebx
    push ecx
    push edi
    mov edi, dword ptr [ebp + 8]
    mov ecx, 0
    mov edx, dword ptr [ebp + 0xc]
    movsx ebx, byte ptr [g_level_header+9]
    shl ebx, 1
L_000437e3:
    add cx, word ptr [edi + ebx + 0x102]
    db 03bh, 0cah    ; cmp ecx, edx (WASM encodes it differently)
    jge short L_000437f4
    sub ebx, 2
    jge short L_000437e3
L_000437f4:
    sub ebx, 2
    jae short L_000437fe
    mov ebx, 0
L_000437fe:
    movzx eax, word ptr [edi + ebx]
    pop edi
    pop ecx
    pop ebx
    leave
    ret
    nop
; view_pick_wall_point - wall hit test for a mouse click in the 3D view.
; Stack args: x (click row), y (column record index), one more int, and five result pointers: texture id, position
; along the wall (0..63), vertical texture row (0..127, 0xFFFF when the click is outside the texture), map cell
; column and map cell row of the wall. Takes the record of that column from g_view_columns, divides the cell index
; by the map width to get column and row, and scans the 128 texture rows for the one under the clicked screen row;
; for walls that are taller than the window the C routines take over. Caller: interact_click.
view_pick_wall_point:
    enter 0, 0
    pushad
    mov eax, dword ptr [ebp + 0x10]
    mov edx, 0x1c
    mul edx
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov esi, dword ptr [ebp + 0x14]
    mov eax, dword ptr [edi + g_view_columns+8]
    mov dword ptr [esi], eax
    mov esi, dword ptr [ebp + 0x18]
    mov eax, dword ptr [edi + g_view_columns+16]
    shr eax, 6
    mov dword ptr [esi], eax
    mov eax, dword ptr [edi + g_view_columns+20]
    mov edx, 0
    movsx ebx, word ptr [g_level_header+1]
    div ebx
    mov esi, dword ptr [ebp + 0x20]
    mov dword ptr [esi], edx
    mov esi, dword ptr [ebp + 0x24]
    mov dword ptr [esi], eax
    mov esi, dword ptr [ebp + 0x1c]
    mov word ptr [esi], 0xffff
    mov ebx, 0
    mov edi, 0
    mov ebx, dword ptr [ebp + 8]
    cmp ebx, dword ptr [g_sintab_tile_count]
    jae short L_000438c2
    mov eax, dword ptr [ebx*4 + g_view_scale_table]
    cmp eax, 0
    je short L_000438c2
    mov edi, dword ptr [ebx*4 + g_tile_data_ptr]
    sub edi, 0x102
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    shr eax, 3
    add eax, 0x84
    shr ebx, 1
    db 02bh, 0c3h    ; sub eax, ebx (WASM encodes it differently)
    db 08bh, 0d0h    ; mov edx, eax (WASM encodes it differently)
    mov ecx, 0
    mov ebx, 0
L_000438a0:
    movzx eax, word ptr [edi + ebx*2]
    db 003h, 0c8h    ; add ecx, eax (WASM encodes it differently)
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    db 003h, 0c2h    ; add eax, edx (WASM encodes it differently)
    cmp eax, dword ptr [ebp + 0xc]
    jge short L_000438b8
    inc ebx
    cmp ebx, 0x80
    jl short L_000438a0
L_000438b8:
    cmp ebx, 0x80
    je short L_000438c2
    mov dword ptr [esi], ebx
L_000438c2:
    popad
    leave
    ret
    xchg ebx, ebx
    nop
; Local helper: scales one 128-row texture column strip to a given number of screen rows with nearest-neighbour
; stepping (16.16 fixed point step = 0x800000 / size) and stores it down a single plane column of the page (80 bytes
; per row), subtracting a shade value that alternates between the two bytes of the shade word on every row (a dither
; of the darkening).
; Stack args: shade word (cl, ch), size (rows, centred in 256 rows, clipped to 0..0x100), source strip, destination
; address.
L_000438c8:
    enter 8, 0
    pushad
    mov edi, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x10]
    mov ecx, dword ptr [ebp + 0xc]
    mov eax, 0x800000
    mov edx, 0
    mov ebx, dword ptr [ebp + 0xc]
    idiv ebx
    mov dword ptr [ebp - 4], eax
    mov eax, 0x100
    sub eax, dword ptr [ebp + 0xc]
    sar eax, 1
    mov ebx, dword ptr [ebp + 0xc]
    sar ebx, 3
    db 003h, 0d8h    ; add ebx, eax (WASM encodes it differently)
    cmp ebx, 0
    jge short L_00043913
    mov eax, dword ptr [ebp - 4]
    neg ebx
    imul ebx
    mov dword ptr [ebp - 8], eax
    mov ebx, 0
    mov ecx, 0x100
L_00043913:
    mov eax, 0x50
    mul ebx
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    db 003h, 0c3h    ; add eax, ebx (WASM encodes it differently)
    cmp eax, 0x100
    jle short L_0004392e
    sub eax, 0x100
    db 02bh, 0c8h    ; sub ecx, eax (WASM encodes it differently)
L_0004392e:
    mov edx, dword ptr [ebp - 4]
    mov ebx, dword ptr [ebp - 8]
    db 08ah, 0e1h    ; mov ah, cl (WASM encodes it differently)
    mov cx, word ptr [ebp + 8]
L_0004393a:
    mov esi, 0
    shld esi, ebx, 0x10
    add esi, dword ptr [ebp + 0x10]
    mov al, byte ptr [esi]
    db 02ah, 0c1h    ; sub al, cl (WASM encodes it differently)
    mov byte ptr [edi], al
    add edi, 0x50
    db 003h, 0dah    ; add ebx, edx (WASM encodes it differently)
    xchg cl, ch
    dec ah
    jne short L_0004393a
    popad
    leave
    ret
    xchg ebx, ebx
; pf_video_set_plane_mask - sets the VGA sequencer map mask (port 3C4h index 2) to the argument so that the
; following stores go to the selected planes.
; Stack arg: mask (bits 0..3). Caller: the scaled sprite drawer in a45680.asm (view_draw_scaled_sprite).
pf_video_set_plane_mask:
    enter 0, 0
    push dx
    mov ah, byte ptr [ebp + 8]
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    pop dx
    leave
    ret
; Local helper of the ray caster (step 3.7 of docs/REFACTOR.md 6.4; not in the original, it fills the 15 bytes of
; alignment behind the module's code): records that the ray crossed the cell s_cast_cell_index, by setting its bit in
; g_view_cast_cells (src/engine/view/x86/castcell.asm).  Called at the ten places where the original ORed 0x440 ("in
; view", "seen") into the cell's map word; at each of them the word was the one at 2 * s_cast_cell_index (esi or edi).
; Keeps every register; the flags are changed (no caller reads the flags the OR left).  The game applies the set to
; its map after the cast (level_apply_view_cells).
L_cast_mark_cell:
    push eax
    mov eax, dword ptr [s_cast_cell_index]
    bts dword ptr [g_view_cast_cells], eax
    pop eax
    ret
_TEXT ends
end
