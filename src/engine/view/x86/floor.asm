; @fragment CODE2:a43de0:1
; a43de0.asm - CODE.2 assembler module of the 3D view: flat floor / ceiling fill, texture-mapped decal
; quadrilaterals and the perspective textured floor / ceiling (3533 bytes of code).
; Entry points: view_fill_floor, view_fill_ceiling, view_draw_decal_quad (called from decal_draw_square),
; view_build_plane_table and view_draw_textured_plane (all called from world_step_and_render). The 3D window is 256
; pixels wide (columns 0x20..0x120) and 256 rows high on the 320x400 mode-X page; g_view_page_base is the address of
; its top-left byte on the current page, 80 bytes per row. All textures are 64x64 bytes (4096 bytes).
; Lookup tables kept here: g_view_row_shade (per distance row, 0..8 colour steps subtracted from the texel so that
; the world fades into darkness; "_rev" is the mirrored table for the other half of the window). The routines patch
; immediates of their own inner loops (self-modifying code, see the separate routines); nothing here may be moved.
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
extrn g_view_side_image:byte
extrn g_view_subcell_row:byte
extrn g_view_subcell_col:byte
extrn g_vars:byte
g_party_facing equ g_vars+000004h        ; state member g_vars.party_facing (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_sintab_block_a:byte
g_sintab_table_hm equ g_game+001dc8h        ; state member g_game.sintab_table_hm (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_game:byte
g_sintab_table_dl equ g_game+002048h        ; state member g_game.sintab_table_dl (include/c2state.h; tools/refactor/statemap.py keeps the offset)
_DATA segment dword public use32 'DATA'
s_quad_col label byte
    db 000h, 000h, 000h, 000h    ; 0005fd20  ....
s_quad_right_vertex label byte
    db 000h, 000h, 000h, 000h    ; 0005fd24  ....
s_quad_left_vertex label byte
    db 000h, 000h, 000h, 000h    ; 0005fd28  ....
s_quad_vertices label byte
    db 000h, 000h, 000h, 000h    ; 0005fd2c  ....
s_quad_vertex_cols label byte
    db 124 dup(0)    ; 0005fd30
s_quad_clip_col_max label byte
    db 020h, 001h, 000h, 000h    ; 0005fdac   ...
s_quad_clip_col_min label byte
    db 020h, 000h, 000h, 000h    ; 0005fdb0   ...
public g_quad_clip_row_max
g_quad_clip_row_max label byte
    db 004h, 001h, 000h, 000h    ; 0005fdb4  ....
public g_quad_clip_row_min
g_quad_clip_row_min label byte
    db 004h, 000h, 000h, 000h    ; 0005fdb8  ....
public g_view_page_base
g_view_page_base label byte
    db 000h, 000h, 000h, 000h    ; 0005fdbc  ....
public g_quad_texture
g_quad_texture label byte
    db 000h, 000h, 000h, 000h    ; 0005fdc0  ....
s_quad_edge_a label byte
    db 000h, 000h, 000h, 000h    ; 0005fdc4  ....
s_quad_edge_a_cols label byte
    db 000h, 000h, 000h, 000h    ; 0005fdc8  ....
s_quad_edge_a_next label byte
    db 000h, 000h, 000h, 000h    ; 0005fdcc  ....
s_quad_edge_a_u label byte
    db 000h, 000h, 000h, 000h    ; 0005fdd0  ....
s_quad_edge_a_v label byte
    db 000h, 000h, 000h, 000h    ; 0005fdd4  ....
s_quad_edge_a_du label byte
    db 000h, 000h, 000h, 000h    ; 0005fdd8  ....
s_quad_edge_a_dv label byte
    db 000h, 000h, 000h, 000h    ; 0005fddc  ....
s_quad_edge_a_row_frac label byte
    db 000h, 000h    ; 0005fde0  ..
s_quad_edge_a_row label byte
    db 000h, 000h    ; 0005fde2  ..
s_quad_edge_a_drow label byte
    db 000h, 000h, 000h, 000h    ; 0005fde4  ....
s_quad_edge_b label byte
    db 000h, 000h, 000h, 000h    ; 0005fde8  ....
s_quad_edge_b_cols label byte
    db 000h, 000h, 000h, 000h    ; 0005fdec  ....
s_quad_edge_b_next label byte
    db 000h, 000h, 000h, 000h    ; 0005fdf0  ....
s_quad_edge_b_u label byte
    db 000h, 000h, 000h, 000h    ; 0005fdf4  ....
s_quad_edge_b_v label byte
    db 000h, 000h, 000h, 000h    ; 0005fdf8  ....
s_quad_edge_b_du label byte
    db 000h, 000h, 000h, 000h    ; 0005fdfc  ....
s_quad_edge_b_dv label byte
    db 000h, 000h, 000h, 000h    ; 0005fe00  ....
s_quad_edge_b_row_frac label byte
    db 000h, 000h    ; 0005fe04  ..
s_quad_edge_b_row label byte
    db 000h, 000h    ; 0005fe06  ..
s_quad_edge_b_drow label byte
    db 000h, 000h, 000h, 000h    ; 0005fe08  ....
s_quad_span_du label byte
    db 000h, 000h, 000h, 000h    ; 0005fe0c  ....
s_quad_span_dv label byte
    db 0, 0, 0, 0
public g_view_row_shade_rev
g_view_row_shade_rev label byte
    db 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    db 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h    ; 0005fe20  ................
    db 001h, 001h, 001h, 001h, 001h, 001h, 001h, 002h, 002h, 002h, 002h, 002h, 002h, 002h, 002h, 002h    ; 0005fe30  ................
    db 002h, 002h, 002h, 002h, 002h, 003h, 003h, 003h, 003h, 003h, 003h, 003h, 003h, 004h
public g_view_row_shade_rev_mid
g_view_row_shade_rev_mid label byte
    db 004h, 004h
    db 004h, 004h, 004h, 004h, 004h, 004h, 004h, 005h, 005h, 005h, 005h, 005h, 005h, 005h, 006h, 006h    ; 0005fe50  ................
    db 006h, 006h, 006h, 006h, 006h, 007h, 007h, 007h, 007h, 007h, 007h, 007h, 008h, 008h, 008h, 008h    ; 0005fe60  ................
    db 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h    ; 0005fe70  ................
    db 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h    ; 0005fe80  ................
    db 008h, 008h, 008h, 008h    ; 0005fe90  ....
public g_view_row_shade
g_view_row_shade label byte
    db 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h    ; 0005fe94  ................
    db 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h    ; 0005fea4  ................
    db 008h, 008h, 008h, 008h, 008h, 008h, 008h, 008h, 007h, 007h, 007h, 007h, 007h, 007h, 007h, 006h    ; 0005feb4  ................
    db 006h, 006h, 006h, 006h, 006h, 006h, 005h, 005h, 005h, 005h, 005h, 005h, 005h, 004h, 004h, 004h    ; 0005fec4  ................
    db 004h, 004h, 004h, 004h, 004h, 004h, 004h, 003h, 003h, 003h, 003h, 003h, 003h, 003h, 003h, 002h    ; 0005fed4  ................
    db 002h, 002h, 002h, 002h, 002h, 002h, 002h, 002h, 002h, 002h, 002h, 002h, 002h, 001h, 001h, 001h    ; 0005fee4  ................
    db 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h, 001h    ; 0005fef4  ................
    db 001h, 001h, 001h, 001h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 0005ff04  ................
s_quad_corner_v label byte
    db 000h, 000h, 000h, 000h    ; 0005ff14  ....
s_quad_corner_u label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 03fh, 000h, 000h, 000h, 03fh, 000h, 000h, 000h    ; 0005ff18  ........?...?...
    db 03fh, 000h, 000h, 000h, 03fh    ; 0005ff28  ?...?
    db 19 dup(0)    ; 0005ff2d
s_plane_dst label byte
    db 000h, 000h, 000h, 000h    ; 0005ff40  ....
public g_plane_row_step
g_plane_row_step label byte
    db 000h, 000h, 000h, 000h    ; 0005ff44  ....
public g_plane_start_offset
g_plane_start_offset label byte
    db 000h, 000h, 000h, 000h    ; 0005ff48  ....
public g_plane_direction
g_plane_direction label byte
    db 000h, 000h, 000h, 000h    ; 0005ff4c  ....
public g_plane_row_count
g_plane_row_count label byte
    db 000h, 000h, 000h, 000h    ; 0005ff50  ....
s_plane_texture label byte
    db 000h, 000h, 000h, 000h    ; 0005ff54  ....
s_plane_row_table label byte
    db 768 dup(0)    ; 0005ff58
s_plane_ret_save label byte
    db 000h, 000h, 000h, 000h    ; 00060258  ....
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public view_fill_floor
public view_fill_ceiling
public view_draw_decal_quad
public view_build_plane_table
public view_draw_textured_plane
; view_fill_floor - fills the floor half of the 3D window with one colour, darkened with distance.
; Stack arg: colour (floor colour of the level). 128 scanlines of 64 bytes (all four planes at once, map mask 0xF)
; from the bottom of the window upward; scanline i is stored with colour - g_view_row_shade[i]. Caller:
; world_step_and_render.
view_fill_floor:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    mov edi, dword ptr [g_view_page_base]
    add edi, 0x50f8
    mov ebx, 0x80
    mov ah, byte ptr [ebp + 8]
L_00043e07:
    db 08ah, 0c4h    ; mov al, ah (WASM encodes it differently)
    sub al, byte ptr [ebx + g_view_row_shade]
    mov ecx, 0x40
    rep stosb
    sub edi, 0x90
    dec ebx
    jne short L_00043e07
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; view_fill_ceiling - fills the ceiling half of the 3D window with one colour, shaded per row like the floor.
; Stack arg: colour (ceiling colour of the level). 128 scanlines of 64 bytes from row 4 downward, colour -
; g_view_row_shade[row]. Caller: world_step_and_render.
view_fill_ceiling:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    mov edi, dword ptr [g_view_page_base]
    add edi, 0x148
    mov ebx, 0x80
    mov ah, byte ptr [ebp + 8]
L_00043e4f:
    db 08ah, 0c4h    ; mov al, ah (WASM encodes it differently)
    sub al, byte ptr [ebx + g_view_row_shade]
    mov ecx, 0x40
    rep stosb
    add edi, 0x10
    dec ebx
    jne short L_00043e4f
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; view_draw_decal_quad - draws a texture-mapped quadrilateral (a wall decal or door panel seen at an angle) with a
; 64x64 texture (g_quad_texture).
; Stack arg: pointer to four (row, column) corner pairs of 8 bytes each (row first, then column, in screen
; coordinates). The routine finds the leftmost and rightmost corner, then walks the two edges (A going one way round
; the quad, B the other) column by column, clipped to rows g_quad_clip_row_min..max and columns 0x20..0x120. For
; every screen column it interpolates the texture coordinates (u, v, 16.16 fixed point) down the span between the
; two edges and writes the texels into the single plane of that column (map mask 1 << (column & 3)), minus a shade
; value that follows the span. Nothing is drawn when the quad is fully outside the window. Caller:
; decal_draw_square.
view_draw_decal_quad:
    enter 0x10, 0
    pushad
    mov dword ptr [ebp - 4], 0x7fffffff
    mov dword ptr [ebp - 8], 0x80000001
    mov dword ptr [ebp - 0xc], 0x7fffffff
    mov dword ptr [ebp - 0x10], 0x80000001
    mov esi, dword ptr [ebp + 8]
    mov edi, offset s_quad_vertices
    mov ecx, 8
    rep movsd
    mov ecx, 4
    mov esi, 0
    mov ebx, 0
L_00043eab:
    mov eax, dword ptr [ebx + s_quad_vertex_cols]
    cmp eax, dword ptr [ebp - 4]
    jge short L_00043ebf
    mov dword ptr [ebp - 4], eax
    mov dword ptr [s_quad_left_vertex], esi
L_00043ebf:
    cmp eax, dword ptr [ebp - 8]
    jle short L_00043ecd
    mov dword ptr [ebp - 8], eax
    mov dword ptr [s_quad_right_vertex], esi
L_00043ecd:
    mov eax, dword ptr [ebx + s_quad_vertices]
    cmp eax, dword ptr [ebp - 0xc]
    jge short L_00043edb
    mov dword ptr [ebp - 0xc], eax
L_00043edb:
    cmp eax, dword ptr [ebp - 0x10]
    jle short L_00043ee3
    mov dword ptr [ebp - 0x10], eax
L_00043ee3:
    inc esi
    add ebx, 8
    dec ecx
    jne short L_00043eab
    mov eax, dword ptr [ebp - 0x10]
    cmp eax, dword ptr [g_quad_clip_row_min]
    jle near ptr L_00043faf
    mov eax, dword ptr [ebp - 0xc]
    cmp eax, dword ptr [g_quad_clip_row_max]
    jge near ptr L_00043faf
    mov eax, dword ptr [ebp - 8]
    cmp eax, dword ptr [s_quad_clip_col_min]
    jle near ptr L_00043faf
    mov eax, dword ptr [ebp - 4]
    cmp eax, dword ptr [s_quad_clip_col_max]
    jge near ptr L_00043faf
    cmp eax, dword ptr [ebp - 8]
    jge near ptr L_00043faf
    mov dword ptr [s_quad_col], eax
    mov edi, offset s_quad_edge_a
    mov dword ptr [s_quad_edge_a], 1
    mov esi, dword ptr [s_quad_left_vertex]
    call L_0004402c
    mov edi, offset s_quad_edge_b
    mov dword ptr [s_quad_edge_b], 3
    mov esi, dword ptr [s_quad_left_vertex]
    call L_0004402c
    mov ecx, dword ptr [s_quad_clip_col_min]
    cmp ecx, dword ptr [s_quad_col]
    jle short L_00043f8c
    sub ecx, dword ptr [s_quad_col]
L_00043f7c:
    push ecx
    call L_00043fb4
    inc dword ptr [s_quad_col]
    pop ecx
    dec ecx
    jne short L_00043f7c
L_00043f8c:
    mov ecx, dword ptr [s_quad_clip_col_max]
    sub ecx, dword ptr [s_quad_col]
L_00043f98:
    push ecx
    call L_00044110
    call L_00043fb4
    pop ecx
    jae short L_00043faf
    inc dword ptr [s_quad_col]
    dec ecx
    jne short L_00043f98
L_00043faf:
    popad
    leave
    ret
    xchg ebx, ebx
; Quad helper (no args): advances both edges by one screen column. Per edge: decrements the remaining column count;
; when it reaches zero loads the next edge segment (via the edge setup routine below), otherwise adds the per-column
; steps du, dv (texture) and drow (screen row) to the current u, v and row. Carry set = edge B is still running.
; Used by view_draw_decal_quad.
L_00043fb4:
    dec dword ptr [s_quad_edge_a_cols]
    jne short L_00043fcf
    mov esi, dword ptr [s_quad_edge_a_next]
    mov edi, offset s_quad_edge_a
    call L_0004402c
    jb short L_00043ff0
    ret
L_00043fcf:
    mov eax, dword ptr [s_quad_edge_a_du]
    add dword ptr [s_quad_edge_a_u], eax
    mov eax, dword ptr [s_quad_edge_a_dv]
    add dword ptr [s_quad_edge_a_v], eax
    mov eax, dword ptr [s_quad_edge_a_drow]
    add dword ptr [s_quad_edge_a_row_frac], eax
L_00043ff0:
    dec dword ptr [s_quad_edge_b_cols]
    jne short L_00044009
    mov esi, dword ptr [s_quad_edge_b_next]
    mov edi, offset s_quad_edge_b
    call L_0004402c
    ret
L_00044009:
    mov eax, dword ptr [s_quad_edge_b_du]
    add dword ptr [s_quad_edge_b_u], eax
    mov eax, dword ptr [s_quad_edge_b_dv]
    add dword ptr [s_quad_edge_b_v], eax
    mov eax, dword ptr [s_quad_edge_b_drow]
    add dword ptr [s_quad_edge_b_row_frac], eax
    stc
    ret
; Quad helper: sets up one edge segment. In: esi = vertex index to start from, edi = edge record (s_quad_edge_a or
; _b; its first dword is the walking direction +1 / +3 = -1 around the four vertices). Skips segments of zero width,
; stops (carry clear) at the right-most vertex. Stores the column count, next vertex, start u and v (corner texture
; coordinates << 16), start row, and the steps du, dv, drow per column (signed 16.16 divisions by the column count).
; Carry set = segment set up.
L_0004402c:
    enter 0xc, 0
    mov dword ptr [ebp - 4], esi
L_00044033:
    mov esi, dword ptr [ebp - 4]
    cmp esi, dword ptr [s_quad_right_vertex]
    jne short L_00044041
    clc
    leave
    ret
L_00044041:
    db 08bh, 0deh    ; mov ebx, esi (WASM encodes it differently)
    add ebx, dword ptr [edi]
    and ebx, 3
    mov dword ptr [ebp - 8], ebx
    shl ebx, 3
    shl esi, 3
    mov eax, dword ptr [ebx + s_quad_vertex_cols]
    sub eax, dword ptr [esi + s_quad_vertex_cols]
    mov dword ptr [edi + 4], eax
    cmp eax, 0
    jne short L_0004406d
    mov eax, dword ptr [ebp - 8]
    mov dword ptr [ebp - 4], eax
    jmp short L_00044033
L_0004406d:
    shl eax, 0x10
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp - 8]
    mov dword ptr [edi + 8], eax
    mov eax, dword ptr [esi + s_quad_corner_u]
    shl eax, 0x10
    mov dword ptr [edi + 0xc], eax
    mov eax, dword ptr [esi + s_quad_corner_v]
    shl eax, 0x10
    mov dword ptr [edi + 0x10], eax
    mov eax, dword ptr [ebx + s_quad_corner_u]
    shl eax, 0x10
    sub eax, dword ptr [edi + 0xc]
    mov edx, 0
    rol eax, 0x10
    cwd
    rol edx, 0x10
    xchg dx, ax
    idiv ecx
    mov dword ptr [edi + 0x14], eax
    mov eax, dword ptr [ebx + s_quad_corner_v]
    shl eax, 0x10
    sub eax, dword ptr [edi + 0x10]
    mov edx, 0
    rol eax, 0x10
    cwd
    rol edx, 0x10
    xchg dx, ax
    idiv ecx
    mov dword ptr [edi + 0x18], eax
    mov eax, dword ptr [esi + s_quad_vertices]
    shl eax, 0x10
    mov dword ptr [edi + 0x1c], eax
    mov eax, dword ptr [ebx + s_quad_vertices]
    sub eax, dword ptr [esi + s_quad_vertices]
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mov ebx, dword ptr [edi + 4]
    shl ebx, 0x10
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    shl eax, 0x10
    mov edx, 0
    rol eax, 0x10
    cwd
    rol edx, 0x10
    xchg dx, ax
    idiv ebx
    mov dword ptr [edi + 0x20], eax
    stc
    leave
    ret
L_0004410c:
    leave
    ret
    xchg ebx, ebx
; Quad helper (no args): draws the vertical span of the current column. Takes the rows of edge A and edge B at this
; column (clipped against g_quad_clip_row_min/max), computes the per-row texture steps du, dv across the span, skips
; the rows above the clip window, selects the plane of the column, then copies texels (texture index = v * 64 + u,
; minus the per-row shade of s_quad_span_dv) to the page, 80 bytes per row. Returns immediately if the span is
; outside the window or empty. ebp is used as the row counter inside the loop (saved and restored).
L_00044110:
    enter 8, 0
    movsx ebx, word ptr [s_quad_edge_a_row]
    cmp ebx, dword ptr [g_quad_clip_row_max]
    jge short L_0004410c
    mov dword ptr [ebp - 4], ebx
    movsx eax, word ptr [s_quad_edge_b_row]
    cmp eax, dword ptr [g_quad_clip_row_min]
    jle short L_0004410c
    mov dword ptr [ebp - 8], eax
    db 02bh, 0c3h    ; sub eax, ebx (WASM encodes it differently)
    inc eax
    cmp eax, 0
    je short L_0004410c
    shl eax, 0x10
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov eax, dword ptr [s_quad_edge_b_u]
    sub eax, dword ptr [s_quad_edge_a_u]
    rol eax, 0x10
    cwd
    shl edx, 0x10
    xchg dx, ax
    idiv ebx
    mov dword ptr [s_quad_span_du], eax
    sar eax, 1
    add eax, dword ptr [s_quad_edge_a_u]
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    mov eax, dword ptr [s_quad_edge_b_v]
    sub eax, dword ptr [s_quad_edge_a_v]
    rol eax, 0x10
    cwd
    shl edx, 0x10
    xchg dx, ax
    idiv ebx
    mov dword ptr [s_quad_span_dv], eax
    sar eax, 1
    add eax, dword ptr [s_quad_edge_a_v]
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov eax, dword ptr [g_quad_clip_row_max]
    cmp dword ptr [ebp - 8], eax
    jle short L_0004419e
    mov dword ptr [ebp - 8], eax
L_0004419e:
    mov eax, dword ptr [ebp - 4]
    cmp eax, dword ptr [g_quad_clip_row_min]
    jge short L_000441dc
    mov eax, 0
    mov eax, dword ptr [g_quad_clip_row_min]
    sub eax, dword ptr [ebp - 4]
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov eax, dword ptr [s_quad_span_du]
    mov edx, 0
    imul ebx
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    mov eax, dword ptr [s_quad_span_dv]
    mov edx, 0
    imul ebx
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov eax, dword ptr [g_quad_clip_row_min]
    mov dword ptr [ebp - 4], eax
L_000441dc:
    db 08bh, 0d6h    ; mov edx, esi (WASM encodes it differently)
    shl edi, 6
    shl dword ptr [s_quad_span_dv], 6
    db 08bh, 0f7h    ; mov esi, edi (WASM encodes it differently)
    and esi, 0xffc00000
    db 003h, 0f2h    ; add esi, edx (WASM encodes it differently)
    sar esi, 0x10
    add esi, dword ptr [g_quad_texture]
    push edx
    db 06bh, 045h, 0fch, 050h    ; imul eax, dword ptr [ebp - 4], 0x50 (WASM encodes it differently)
    mov ebx, dword ptr [s_quad_col]
    shr ebx, 2
    db 003h, 0d8h    ; add ebx, eax (WASM encodes it differently)
    add ebx, dword ptr [g_view_page_base]
    mov edx, 0x3c4
    mov eax, 0x102
    mov ecx, dword ptr [s_quad_col]
    and ecx, 3
    shl ah, cl
    out dx, ax
    pop edx
    mov ecx, dword ptr [ebp - 8]
    sub ecx, dword ptr [ebp - 4]
    inc ecx
    push ebp
    mov ebp, dword ptr [ebp - 4]
L_00044234:
    mov al, byte ptr [esi]
    sub al, byte ptr ds:[ebp + s_quad_span_dv]
    inc ebp
    mov byte ptr [ebx], al
    add edx, dword ptr [s_quad_span_du]
    add edi, dword ptr [s_quad_span_dv]
    db 08bh, 0f7h    ; mov esi, edi (WASM encodes it differently)
    and esi, 0xffc00000
    db 003h, 0f2h    ; add esi, edx (WASM encodes it differently)
    sar esi, 0x10
    add esi, dword ptr [g_quad_texture]
    add ebx, 0x50
    dec ecx
    jne short L_00044234
    pop ebp
    leave
    ret
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
; Trig helper, entry 1 (eax = angle in degrees): subtracts 270 and falls into the sine lookup below, i.e. returns
; the cosine-like value of the angle (phase shifted quarter turn).
L_00044270:
    sub eax, 0x10e
; Trig helper, entry 2 (eax = angle in degrees, ebx = sine table pointer): looks up the sine of the angle in the
; quarter-wave table (word entries, stride 4 bytes, one per degree up to 90), folding the angle into its quadrant
; (0x5a, 0xb4, 0x10e = 90, 180, 270 degrees). Result eax = (entry + 1) / 4, negated in the second half of the turn;
; the angle is first reduced modulo 360 (0x168). Registers edx, edi are clobbered.
L_00044275:
    test eax, 0x80000000
    jns short L_00044283
    add eax, 0x168
    jmp short L_00044275
L_00044283:
    cmp eax, 0x168
    jl short L_0004428f
    sub eax, 0x168
L_0004428f:
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    db 02bh, 0d2h    ; sub edx, edx (WASM encodes it differently)
    cmp eax, 0x10e
    jl short L_000442a9
    mov edx, 3
    sub edi, 0x168
    neg edi
    jmp short L_000442cf
L_000442a9:
    cmp eax, 0xb4
    jl short L_000442bd
    mov edx, 2
    sub edi, 0xb4
    jmp short L_000442cf
L_000442bd:
    cmp eax, 0x5a
    jl short L_000442cf
    mov edx, 1
    sub edi, 0xb4
    neg edi
L_000442cf:
    movzx eax, word ptr [ebx + edi*4]
    inc eax
    shr eax, 2
    test edx, 2
    je short L_000442e1
    neg eax
L_000442e1:
    ret
    xchg ebx, ebx
; Textured plane helper: draws one scanline of the textured floor / ceiling at full detail. Called with the start
; coordinates (u in edx, v in eax) and steps (ebx, ebp) on the stack (four pairs, one per plane, pushed by the
; caller; the return address is saved in s_plane_ret_save while the stack is used as argument area). For each of the
; four planes in turn (map mask 8, 4, 2, 1) it calls the unrolled texel run below, so every plane gets every fourth
; pixel of the 256-pixel row; the steps are multiplied by 4.
L_000442e4:
    pop dword ptr [s_plane_ret_save]
    mov edi, dword ptr [s_plane_dst]
    mov dx, 0x3c4
    mov ax, 0x802
    out dx, ax
    pop edx
    pop eax
    shl ebp, 2
    shl ebx, 2
    call L_00044350
    mov edi, dword ptr [s_plane_dst]
    mov dx, 0x3c4
    mov ax, 0x402
    out dx, ax
    pop edx
    pop eax
    call L_00044350
    mov edi, dword ptr [s_plane_dst]
    mov dx, 0x3c4
    mov ax, 0x202
    out dx, ax
    pop edx
    pop eax
    call L_00044350
    mov edi, dword ptr [s_plane_dst]
    mov dx, 0x3c4
    mov ax, 0x102
    out dx, ax
    pop edx
    pop eax
    push dword ptr [s_plane_ret_save]
    xchg ebx, ebx
    nop
; Textured plane helper (unrolled): writes 64 consecutive texels of one plane. Per texel: u += step_u (ebx), v +=
; step_v (ebp), index = (v >> 26 << 6 | u >> 26) via two shld, texel = texture[index] - shade (ah), stosb. In: edx =
; u, eax = v, ebx, ebp = steps, ah = shade, edi = destination (s_plane_dst), s_plane_texture = texture base.
L_00044350:
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    shld esi, edx, 6
    shld esi, eax, 6
    add esi, dword ptr [s_plane_texture]
    lodsb
    db 02ah, 0c4h    ; sub al, ah (WASM encodes it differently)
    stosb
    ret
    xchg ebx, ebx
    nop
; Textured plane helper: low-detail variant of the scanline routine above, used for the rows beyond the first 0x50.
; Draws the row in two passes with the map masks 0xC and 0x3 (each texel stored to two neighbouring planes, so the
; horizontal resolution is halved) using the same unrolled run; the steps are multiplied by 4. Arguments on the
; stack as for the full-detail version.
L_00044954:
    pop dword ptr [s_plane_ret_save]
    mov edi, dword ptr [s_plane_dst]
    mov dx, 0x3c4
    mov ax, 0xc02
    out dx, ax
    pop edx
    pop eax
    shl ebp, 2
    shl ebx, 2
    call L_00044350
    mov edi, dword ptr [s_plane_dst]
    mov dx, 0x3c4
    mov ax, 0x302
    out dx, ax
    pop edx
    pop eax
    call L_00044350
    push dword ptr [s_plane_ret_save]
    org 0d5fh
    dec ecx
    jne short L_00044ae5
    mov byte ptr [L_00044b77], al
    mov ecx, dword ptr [g_plane_row_count]
    sub ecx, 0x50
    cmp ecx, 0
    jle short L_00044baa
L_00044b55:
    push ecx
    push edi
    push esi
    mov bp, word ptr [esi]
    mov bx, word ptr [esi + 2]
    mov al, byte ptr [esi + 4]
    mov dl, byte ptr [esi + 5]
    db 004h
L_00044b66:
    db 0dfh
    db 080h, 0c2h
L_00044b69:
    db 0dfh
    shl eax, 0x18
    shl edx, 0x18
    shl ebp, 0x10
    shl ebx, 0x10
    db 0b4h
L_00044b77:
    db 0dfh
    push eax
    push edx
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    push eax
    push edx
    call L_00044954
    pop esi
    pop edi
    pop ecx
    sub edi, dword ptr [g_plane_direction]
    add esi, 6
    mov eax, dword ptr [g_plane_row_step]
    add dword ptr [s_plane_dst], eax
    mov al, byte ptr [edi]
    mov byte ptr [L_00044b77], al
    dec ecx
    jne short L_00044b55
L_00044baa:
    popad
    leave
    ret
    org 0cfah
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov al, byte ptr [edi]
    mov byte ptr [L_00044b07], al
    org 0cadh
    mov byte ptr [L_00044af6], al
    mov byte ptr [L_00044b66], al
    org 0c9eh
    mov byte ptr [L_00044af9], al
    mov byte ptr [L_00044b69], al
    org 0bd3h
    push eax
    sub eax, 0x20
    jge short L_000449be
    add eax, 0x168
L_000449be:
    push eax
    call L_00044270
    mov word ptr [L_00044a11], ax
    pop eax
    call L_00044275
    mov word ptr [L_00044a27], ax
    pop eax
    add eax, 0x5a
    cmp eax, 0x168
    jl short L_000449e6
    sub eax, 0x168
L_000449e6:
    push eax
    call L_00044270
    mov word ptr [L_00044a3d], ax
    pop eax
    call L_00044275
    mov word ptr [L_00044a54], ax
    org 0d03h
    jmp short L_00044ae5
L_00044ae5:
    push ecx
    push edi
    push esi
    mov bp, word ptr [esi]
    mov bx, word ptr [esi + 2]
    mov al, byte ptr [esi + 4]
    mov dl, byte ptr [esi + 5]
    db 004h
L_00044af6:
    db 0dfh
    db 080h, 0c2h
L_00044af9:
    db 0dfh
    shl eax, 0x18
    shl edx, 0x18
    shl ebp, 0x10
    shl ebx, 0x10
    db 0b4h
L_00044b07:
    db 0dfh
    push eax
    push edx
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    push eax
    push edx
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    push eax
    push edx
    db 003h, 0c5h    ; add eax, ebp (WASM encodes it differently)
    db 003h, 0d3h    ; add edx, ebx (WASM encodes it differently)
    push eax
    push edx
    call L_000442e4
    pop esi
    pop edi
    pop ecx
    sub edi, dword ptr [g_plane_direction]
    add esi, 6
    mov eax, dword ptr [g_plane_row_step]
    add dword ptr [s_plane_dst], eax
    mov al, byte ptr [edi]
    mov byte ptr [L_00044b07], al
    org 0cb7h
    mov eax, dword ptr [g_plane_start_offset]
    add eax, dword ptr [g_view_page_base]
    mov dword ptr [s_plane_dst], eax
    mov eax, dword ptr [g_view_side_image]
    add eax, 2
    mov dword ptr [s_plane_texture], eax
    mov esi, offset s_plane_row_table
    mov ecx, dword ptr [g_plane_row_count]
    cmp ecx, 0x50
    jl short L_00044ac9
    mov ecx, 0x50
L_00044ac9:
    mov eax, 0x7f
    imul eax, dword ptr [g_plane_direction]
    mov edi, offset g_view_row_shade
    org 0ca8h
    mov al, byte ptr [g_view_subcell_col]
    org 0c1eh
    mov esi, 0
    mov edi, offset s_plane_row_table
    mov ecx, 0x80
    jmp short L_00044a0f
L_00044a0f:
    db 066h, 0b8h
L_00044a11:
    db 0dfh, 03ch
    mov dx, word ptr [esi + g_sintab_table_hm]
    imul dx
    shld dx, ax, 3
    mov byte ptr [edi + 5], dl
    db 066h, 0b8h
L_00044a27:
    db 0dfh, 03ch
    mov dx, word ptr [esi + g_sintab_table_hm]
    imul dx
    shld dx, ax, 3
    mov byte ptr [edi + 4], dl
    db 066h, 0b8h
L_00044a3d:
    db 0dfh, 03ch
    mov dx, word ptr [esi + g_sintab_table_dl]
    imul dx
    shld dx, ax, 3
    mov word ptr [edi + 2], dx
    db 066h, 0b8h
L_00044a54:
    db 0dfh, 03ch
    mov dx, word ptr [esi + g_sintab_table_dl]
    imul dx
    shld dx, ax, 3
    mov word ptr [edi], dx
    add esi, 2
    add edi, 6
    dec ecx
    jne short L_00044a0f
    popad
    leave
    ret
; view_draw_textured_plane - draws the perspective textured floor or ceiling of the 3D window.
; No stack args; the parameters are in the g_plane_* variables (row step, start offset, direction, row count) and in
; the row table built by view_build_plane_table. For each visible row it walks the 64x64 texture (s_plane_texture)
; along the line given by the row table (start u, v and the per-pixel steps), writing four planes per four pixels
; with the shade of that row from g_view_row_shade. The shade bytes are patched into the immediates of the inner
; loop on entry (self-modifying code); the first 0x50 rows use the full-detail scanline routine, the rows beyond
; that the low-detail one. The view sub-cell position (g_view_subcell_row / g_view_subcell_col) is read for the
; texture phase. Caller: world_step_and_render.
view_draw_textured_plane:
    enter 0, 0
    pushad
    mov al, byte ptr [g_view_subcell_row]
    org 0bb4h
    ret
    xchg ebx, ebx
    nop
; view_build_plane_table - builds the per-row table s_plane_row_table of the textured floor / ceiling.
; 128 entries of six bytes (two bytes and two words: start texture offsets and the per-pixel steps for that distance
; row) computed from the sine / cosine of the facing (g_party_facing; angles 360 - facing and the +90 / -32 degree
; variants through the trig helpers) and the per-row perspective scales; four immediates of the drawing routine are
; patched here as well. Rebuilt whenever the facing changes. Caller: world_step_and_render.
view_build_plane_table:
    enter 0, 0
    pushad
    mov ebx, 0
    mov ebx, dword ptr [g_sintab_block_a]
    mov eax, 0x168
    sub eax, dword ptr [g_party_facing]
_TEXT ends
end
