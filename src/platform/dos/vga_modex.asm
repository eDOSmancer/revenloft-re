; @fragment CODE1:a19ca0:1
; a19ca0.asm - CODE.1 assembler module: the VGA mode-X video primitives (4920 bytes of code); twin of CODE.2
; a39922.asm.
; Entry points: pf_video_* (mode set, fill, line, palette, page handling, rectangle copy and read/write, sprite
; blits), pf_video_sprite_* helpers and pf_video_pixel_address (also used by the scaled blitters of a1c7a0.asm). In CODE.1 the
; pixel-put routine of CODE.2 is an empty stub and the text-mode switch has the name of CODE.2 (pf_video_set_text_mode).
; Video primitives of the game: all drawing goes to the 320x400 (or 320x200) unchained VGA mode X. A pixel (row,
; column) lives in plane column & 3 at byte row * 80 + column / 4 of the page; pages are 0x8000 (400 rows) or 0x4000
; (200 rows) bytes apart from 0xA0000. Almost all routines take their arguments on the stack, save the registers
; they use, and return nothing; g_vga_state holds the current raster operation byte. The draw base and page size
; live in the s_vga_* variables of the data block above. Functions that copy page to page use the VGA latches (write
; mode 1), the others select planes through the sequencer map mask (port 3C4h index 2) and the graphics controller
; read map select (3CEh index 4).
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
_DATA segment dword public use32 'DATA'
public g_vga_state
g_vga_state label byte
    db 000h    ; 00032b28  .
s_vga_noclear label byte
    db 000h, 000h, 000h, 000h    ; 00032b29  ....
s_vga_mode label byte
    db 000h, 000h, 000h, 000h    ; 00032b2d  ....
s_vga_page label byte
    db 000h, 000h, 000h, 000h    ; 00032b31  ....
s_vga_row_shift_a label byte
    db 000h, 000h, 000h, 000h    ; 00032b35  ....
s_vga_row_shift_b label byte
    db 000h, 000h, 000h, 000h    ; 00032b39  ....
s_vga_split_line label byte
    db 000h, 000h, 000h, 000h    ; 00032b3d  ....
s_vga_row_bytes label byte
    db 000h, 000h, 000h, 000h    ; 00032b41  ....
s_vga_unused_45 label byte
    db 000h, 000h, 000h, 000h    ; 00032b45  ....
s_vga_page_base label byte
    db 000h, 000h, 000h, 000h    ; 00032b49  ....
s_vga_page_paragraphs label byte
    db 000h, 000h, 000h, 000h    ; 00032b4d  ....
s_vga_line_x1 label byte
    db 000h, 000h, 000h, 000h    ; 00032b51  ....
s_vga_line_x2 label byte
    db 000h, 000h, 000h, 000h    ; 00032b55  ....
s_vga_line_dx label byte
    db 000h, 000h, 000h, 000h    ; 00032b59  ....
s_vga_line_dy label byte
    db 000h, 000h, 000h, 000h    ; 00032b5d  ....
s_vga_blit_flag label byte
    db 000h, 000h, 000h, 000h    ; 00032b61  ....
s_vga_blit_a label byte
    db 000h, 000h, 000h, 000h    ; 00032b65  ....
s_vga_blit_b label byte
    db 000h, 000h, 000h, 000h    ; 00032b69  ....
s_vga_blit_c label byte
    db 000h, 000h, 000h, 000h    ; 00032b6d  ....
s_vga_blit_mode label byte
    db 000h, 000h, 000h, 000h    ; 00032b71  ....
s_vga_blit_d label byte
    db 000h, 000h, 000h, 000h    ; 00032b75  ....
s_vga_blit_planes label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 00032b79  .......
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public pf_video_set_mode
public pf_video_set_text_mode
public pf_video_fill_rect
public pf_video_set_palette
public pf_video_draw_line
public pf_video_scroll_cols
public pf_video_scroll_rows
public pf_video_set_draw_page
public pf_video_show_page
public pf_video_copy_page
public pf_video_copy_rect
public pf_video_set_split_row
public pf_video_read_rect
public pf_video_write_rect
public pf_video_sprite_data_size
public pf_video_sprite_store_chunky
public pf_video_sprite_mirror
public pf_video_sprite_flip
public pf_video_blit
public pf_video_blit_shaded
public pf_video_blit_remap
public pf_video_blit_clip
public pf_video_blit_shaded_clip
public pf_video_sprite_remap
public pf_video_pixel_address
; pf_video_set_mode - switches the VGA into unchained 256-colour "mode X".
; Stack args: mode (1 = 320x200 with 16 KB pages, 3 = 320x400 with 32 KB pages; bit 7 = keep the screen contents
; instead of clearing the video memory), info (pointer to the video info record). Sets BIOS mode 13h (unless already
; active), turns chain-4 off and word/dword addressing off (sequencer index 4, graphics controller index 5/6, CRTC
; 9, 14h, 17h), resets draw page, start address, split row (0xff = off) and the module state (s_vga_*), and fills
; the info record: byte +1 = 2, word +3 = rows (200 or 400), word +5 = columns (320). Result: 0x0d.
; Caller: gfx_set_mode.
pf_video_set_mode:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [s_vga_noclear], eax
    and dword ptr [s_vga_noclear], 0x80
    and eax, 0x7f
    mov dword ptr [s_vga_mode], eax
    mov dword ptr [s_vga_split_line], 0xc8
    mov dword ptr [s_vga_row_bytes], 0x50
    mov dword ptr [s_vga_page_base], 0xa0000
    mov dword ptr [s_vga_page], 0
    mov byte ptr [g_vga_state], 0
    mov dword ptr [s_vga_page_paragraphs], 0x400
    mov dword ptr [s_vga_row_shift_a], 4
    mov dword ptr [s_vga_row_shift_b], 2
    call L_0001af08
    cmp dword ptr [s_vga_mode], 3
    jne short L_00019d28
    mov dword ptr [s_vga_page_paragraphs], 0x800
L_00019d28:
    mov ah, 0xf
    int 0x10
    cmp al, 0x13
    je short L_00019d36
    mov ax, 0x13
    int 0x10
L_00019d36:
    mov dx, 0x3ce
    mov ah, byte ptr [g_vga_state]
    mov al, 3
    out dx, ax
    mov dx, 0x3c4
    mov al, 4
    out dx, al
    inc dx
    in al, dx
    and al, 0xf7
    or al, 4
    out dx, al
    mov dx, 0x3ce
    mov al, 5
    out dx, al
    inc dx
    in al, dx
    and al, 0xef
    out dx, al
    dec dx
    mov al, 6
    out dx, al
    inc dx
    in al, dx
    and al, 0xfd
    out dx, al
    call L_0001af08
    mov dx, 0x3d4
    mov al, 9
    out dx, al
    inc dx
    in al, dx
    cmp dword ptr [s_vga_mode], 3
    jne short L_00019d87
    and al, 0xe0
    jmp short L_00019d89
L_00019d87:
    mov al, 0x41
L_00019d89:
    out dx, al
    dec dx
    mov al, 0x14
    out dx, al
    inc dx
    in al, dx
    and al, 0xbf
    out dx, al
    dec dx
    mov al, 0x17
    out dx, al
    inc dx
    in al, dx
    or al, 0x40
    out dx, al
    db 033h, 0dbh    ; xor ebx, ebx (WASM encodes it differently)
    call L_0001af64
    mov ecx, 0xff
    call L_0001af80
    mov ebx, 0xc8
    mov ecx, 0x140
    cmp dword ptr [s_vga_mode], 3
    jne short L_00019dc6
    shl ebx, 1
L_00019dc6:
    mov dword ptr [s_vga_unused_45], ebx
    mov ax, 0x20d
    mov dword ptr [s_vga_noclear], 0
    mov edi, dword ptr [ebp + 0xc]
    mov byte ptr [edi + 1], ah
    mov word ptr [edi + 3], bx
    mov word ptr [edi + 5], cx
    and eax, 0xff
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_set_text_mode - returns to BIOS text mode 3 (int 10h AX = 3) after clearing the video memory (unless the
; keep-screen flag is set).
; No args. Caller: gfx_set_mode (mode 0xff).
pf_video_set_text_mode:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    call L_0001af08
    mov ax, 3
    int 0x10
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
    jmp short L_00019e8c
    xchg ebx, ebx
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    call L_0001aea8
    mov dx, 0x3ce
    db 08ah, 0e1h    ; mov ah, cl (WASM encodes it differently)
    mov al, 4
    out dx, ax
    mov ah, 1
    shl ah, cl
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    mov dx, 0x3ce
    mov ah, byte ptr [g_vga_state]
    mov al, 3
    out dx, ax
    mov al, byte ptr [ebx]
    mov eax, dword ptr [ebp + 0x10]
    mov byte ptr [ebx], al
    mov ax, 3
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    call L_0001aea8
    db 08ah, 0e1h    ; mov ah, cl (WASM encodes it differently)
    mov al, 4
    mov dx, 0x3ce
    out dx, ax
    mov al, byte ptr [ebx]
    db 032h, 0e4h    ; xor ah, ah (WASM encodes it differently)
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
L_00019e8c:
    enter 0, 0
    push ebx
    mov ebx, dword ptr [ebp + 8]
    mov al, byte ptr cs:[ebx + L_00019ea3]
    mov byte ptr [g_vga_state], al
    pop ebx
    leave
    ret
L_00019ea3:
    add byte ptr [eax], cl
    adc byte ptr [eax], bl
L_00019ea7:
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_fill_rect - fills a rectangle of the draw page with one colour.
; Stack args: row, column, rows, columns, colour. Edge columns that do not fill a whole 4-pixel byte use masked
; stores (masks 0xF << phase on the left, shifted on the right); the middle bytes are stored on all four planes at
; once (map mask 0xFF, rep stosw / stosb). With a raster operation other than replace every byte is read, combined
; and written back instead.
; Callers: many (screen clears, HUD panels, cut scenes, credits).
pf_video_fill_rect:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    mov ebx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 0x14]
    mov eax, dword ptr [ebp + 0x18]
    cmp ebx, 0
    jle short L_00019ea7
    cmp esi, 0
    jle short L_00019ea7
    push eax
    push ebx
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08bh, 0d9h    ; mov ebx, ecx (WASM encodes it differently)
    call L_0001aea8
    mov dh, 0xf
    shl dh, cl
    db 032h, 0edh    ; xor ch, ch (WASM encodes it differently)
    dec esi
    xor cl, 3
    db 02bh, 0f1h    ; sub esi, ecx (WASM encodes it differently)
    jbe short L_00019f01
    dec esi
    db 08bh, 0ceh    ; mov ecx, esi (WASM encodes it differently)
    and ecx, 3
    db 02bh, 0f1h    ; sub esi, ecx (WASM encodes it differently)
    xor cl, 3
    mov dl, 0xf0
    sar dl, cl
    not dl
    shr esi, 2
    jmp short L_00019f15
L_00019f01:
    add esi, 3
    db 08bh, 0ceh    ; mov ecx, esi (WASM encodes it differently)
    xor cl, 3
    mov dl, 0xf0
    sar dl, cl
    not dl
    db 022h, 0f2h    ; and dh, dl (WASM encodes it differently)
    db 032h, 0d2h    ; xor dl, dl (WASM encodes it differently)
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
L_00019f15:
    mov edi, dword ptr [s_vga_row_bytes]
    db 02bh, 0feh    ; sub edi, esi (WASM encodes it differently)
    dec edi
    cmp dl, 0
    je short L_00019f25
    dec di
L_00019f25:
    pop ecx
    push edx
    mov dx, 0x3ce
    mov ah, byte ptr [g_vga_state]
    mov al, 3
    out dx, ax
    cmp ah, 0
    je short L_00019fb0
    pop edx
    pop eax
    push ebp
    db 08bh, 0e9h    ; mov ebp, ecx (WASM encodes it differently)
    db 08ah, 0e8h    ; mov ch, al (WASM encodes it differently)
L_00019f41:
    push edx
    db 066h, 08bh, 0c2h    ; mov ax, dx (WASM encodes it differently)
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    mov ah, byte ptr [ebx]
    mov byte ptr [ebx], ch
    inc ebx
    cmp esi, 0
    je short L_00019f68
    mov ax, 0xff02
    out dx, ax
    db 08bh, 0c6h    ; mov eax, esi (WASM encodes it differently)
L_00019f5f:
    mov ah, byte ptr [ebx]
    mov byte ptr [ebx], ch
    inc ebx
    dec al
    jne short L_00019f5f
L_00019f68:
    pop edx
    cmp dl, 0
    je short L_00019f81
    push edx
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    mov ah, byte ptr [ebx]
    mov byte ptr [ebx], ch
    inc ebx
    pop edx
L_00019f81:
    db 003h, 0dfh    ; add ebx, edi (WASM encodes it differently)
    dec ebp
    jne short L_00019f41
    pop ebp
    mov dx, 0x3ce
    mov ax, 3
    out dx, ax
    jmp short L_0001a007
    nop
L_00019f94:
    db 08bh, 0e8h    ; mov ebp, eax (WASM encodes it differently)
    mov ax, 0xff02
    out dx, ax
    mov eax, dword ptr [s_vga_row_bytes]
    org 03d9h
    mov ecx, dword ptr [ebp + 0x14]
    sub ecx, dword ptr [ebp + 0xc]
    je short L_0001a0f4
    jns short L_0001a097
    neg ecx
    mov ebx, dword ptr [ebp + 0x14]
    xchg dword ptr [ebp + 0xc], ebx
    mov dword ptr [ebp + 0x14], ebx
    mov ebx, dword ptr [ebp + 0x10]
    xchg dword ptr [ebp + 8], ebx
    mov dword ptr [ebp + 0x10], ebx
L_0001a097:
    mov ebx, dword ptr [ebp + 0x10]
    sub ebx, dword ptr [ebp + 8]
    je near ptr L_0001a130
    jns short L_0001a0a9
    neg ebx
    neg esi
L_0001a0a9:
    push esi
    mov dword ptr [ebp - 0xc], offset L_0001a19c
    db 03bh, 0d9h    ; cmp ebx, ecx (WASM encodes it differently)
    jle short L_0001a0be
    mov dword ptr [ebp - 0xc], offset L_0001a1d4
    xchg ecx, ebx
L_0001a0be:
    shl ebx, 1
    mov dword ptr [ebp - 4], ebx
    db 02bh, 0d9h    ; sub ebx, ecx (WASM encodes it differently)
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    db 02bh, 0d9h    ; sub ebx, ecx (WASM encodes it differently)
    mov dword ptr [ebp - 8], ebx
    push ecx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov al, 2
    mov ah, 1
    shl ah, cl
    mov dx, 0x3c4
    out dx, ax
    pop ecx
    inc ecx
    pop ebx
    xchg dword ptr [s_vga_line_x1], eax
    org 0301h
    mul esi
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    shr ecx, 1
    db 08bh, 0c5h    ; mov eax, ebp (WASM encodes it differently)
    rep stosw
    pop ebp
    jmp short L_0001a007
    nop
L_00019fb0:
    pop edx
    pop eax
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    push ebp
    xchg ecx, esi
    db 08bh, 0efh    ; mov ebp, edi (WASM encodes it differently)
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    db 08bh, 0dah    ; mov ebx, edx (WASM encodes it differently)
    mov dx, 0x3c4
    db 00bh, 0edh    ; or ebp, ebp (WASM encodes it differently)
    jne short L_00019fcd
    cmp ebx, 0xf0f
    je short L_00019f94
L_00019fcd:
    push esi
    push ecx
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    db 08ah, 0e7h    ; mov ah, bh (WASM encodes it differently)
    mov al, 2
    out dx, ax
    db 08bh, 0c6h    ; mov eax, esi (WASM encodes it differently)
    stosb
    mov ax, 0xff02
    out dx, ax
    db 066h, 08bh, 0c6h    ; mov ax, si (WASM encodes it differently)
    cmp ecx, 0
    je short L_00019ff1
    shr ecx, 1
    rep stosw
    db 013h, 0c9h    ; adc ecx, ecx (WASM encodes it differently)
    rep stosb
L_00019ff1:
    cmp bl, 0
    je short L_00019fff
    db 08ah, 0e3h    ; mov ah, bl (WASM encodes it differently)
    mov al, 2
    out dx, ax
    db 08bh, 0c6h    ; mov eax, esi (WASM encodes it differently)
    stosb
L_00019fff:
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    pop ecx
    pop esi
    dec esi
    jne short L_00019fcd
    pop ebp
L_0001a007:
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_set_palette - loads a block of the VGA DAC.
; Stack args: palette (pointer to 6-bit RGB triples), first (first colour index), count (number of BYTES, 3 per
; colour). Writes the index to port 3C8h and the data to 3C9h with rep outsb, in blocks of 0xC0 bytes (64 colours)
; with a wait for the vertical retrace before each block to avoid snow. Callers: gfx_set_palette (whole palette,
; count 0x300), gfx_set_palette_range.
pf_video_set_palette:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 8]
    mov dx, 0x3c8
    out dx, al
    mov dx, 0x3c9
    db 08bh, 0d9h    ; mov ebx, ecx (WASM encodes it differently)
L_0001a02d:
    call L_0001af34
    cmp ebx, 0xc0
    jle short L_0001a049
    mov ecx, 0xc0
    rep outsb
    sub ebx, 0xc0
    jmp short L_0001a02d
L_0001a049:
    cmp ebx, 0
    je short L_0001a052
    db 08bh, 0cbh    ; mov ecx, ebx (WASM encodes it differently)
    rep outsb
L_0001a052:
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_draw_line - draws a line with a Bresenham stepper.
; Stack args: row0, column0, row1, column1, colour. Dispatches on the major axis (x-major / y-major loops with the
; error terms in the frame); the plane mask is rotated per pixel on x steps. Vertical lines (dx = 0) use one map
; mask per column; horizontal lines (dy = 0) store whole bytes with edge masks. Callers: gfx_hline, gfx_vline,
; automap_draw_facing_marker, credits_draw_lines, ui_msgbox.
pf_video_draw_line:
    enter 0xc, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov dx, 0x3ce
    mov ah, byte ptr [g_vga_state]
    mov al, 3
    out dx, ax
    mov esi, dword ptr [s_vga_row_bytes]
    org 044fh
    jmp dword ptr [ebp - 0xc]
    xchg ebx, ebx
L_0001a0f4:
    mov eax, dword ptr [ebp + 8]
    mov ebx, dword ptr [ebp + 0x10]
    db 08bh, 0cbh    ; mov ecx, ebx (WASM encodes it differently)
    db 02bh, 0c8h    ; sub ecx, eax (WASM encodes it differently)
    jge short L_0001a104
    neg ecx
    db 08bh, 0c3h    ; mov eax, ebx (WASM encodes it differently)
L_0001a104:
    inc ecx
    push ecx
    db 08bh, 0d0h    ; mov edx, eax (WASM encodes it differently)
    mov ecx, dword ptr [ebp + 0xc]
    call L_0001aea8
    mov ah, 1
    shl ah, cl
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    pop ecx
    mov eax, dword ptr [ebp + 0x18]
L_0001a120:
    mov ah, byte ptr [ebx]
    mov byte ptr [ebx], al
    db 003h, 0deh    ; add ebx, esi (WASM encodes it differently)
    dec ecx
    jne short L_0001a120
    jmp near ptr L_0001a209
    xchg ebx, ebx
L_0001a130:
    cld
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov dh, 0xf
    shl dh, cl
    mov ecx, dword ptr [ebp + 0x14]
    and cl, 3
    xor cl, 3
    mov dl, 0xf0
    sar dl, cl
    not dl
    mov eax, dword ptr [ebp + 0x14]
    mov ebx, dword ptr [ebp + 0xc]
    mov cl, 2
    shr eax, cl
    shr ebx, cl
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    db 02bh, 0cbh    ; sub ecx, ebx (WASM encodes it differently)
    db 08bh, 0dah    ; mov ebx, edx (WASM encodes it differently)
    mov eax, dword ptr [ebp + 0x18]
    xchg esi, eax
    mov al, 2
    mov dx, 0x3c4
    db 00ah, 0ffh    ; or bh, bh (WASM encodes it differently)
    js short L_0001a184
    db 00bh, 0c9h    ; or ecx, ecx (WASM encodes it differently)
    jne short L_0001a179
    db 022h, 0dfh    ; and bl, bh (WASM encodes it differently)
    jmp short L_0001a191
L_0001a179:
    db 08ah, 0e7h    ; mov ah, bh (WASM encodes it differently)
    out dx, ax
    xchg esi, eax
    mov ah, byte ptr [edi]
    stosb
    dec ecx
    je short L_0001a190
L_0001a184:
    xchg esi, eax
    mov ah, 0xff
    out dx, ax
    xchg esi, eax
L_0001a18a:
    mov ah, byte ptr [edi]
    stosb
    dec ecx
    jne short L_0001a18a
L_0001a190:
    xchg esi, eax
L_0001a191:
    db 08ah, 0e3h    ; mov ah, bl (WASM encodes it differently)
    out dx, ax
    xchg esi, eax
    mov ah, byte ptr [edi]
    stosb
    jmp short L_0001a209
    nop
L_0001a19c:
    mov eax, dword ptr [ebp + 0x18]
L_0001a19f:
    mov ah, byte ptr [edi]
    mov byte ptr [edi], al
    xchg dword ptr [s_vga_line_x1], eax
    shl ah, 1
    and ah, 0xf
    db 00ah, 0e4h    ; or ah, ah (WASM encodes it differently)
    jne short L_0001a1b5
    mov ah, 1
    inc edi
L_0001a1b5:
    out dx, ax
    xchg dword ptr [s_vga_line_x1], eax
    db 00bh, 0f6h    ; or esi, esi (WASM encodes it differently)
    jns short L_0001a1c9
    add esi, dword ptr [ebp - 4]
    dec ecx
    jne short L_0001a19f
    jmp short L_0001a209
L_0001a1c9:
    add esi, dword ptr [ebp - 8]
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    dec ecx
    jne short L_0001a19f
    jmp short L_0001a209
    nop
L_0001a1d4:
    mov eax, dword ptr [ebp + 0x18]
L_0001a1d7:
    mov ah, byte ptr [edi]
    mov byte ptr [edi], al
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    db 00bh, 0f6h    ; or esi, esi (WASM encodes it differently)
    jns short L_0001a1e9
    add esi, dword ptr [ebp - 4]
    dec ecx
    jne short L_0001a1d7
    jmp short L_0001a209
L_0001a1e9:
    xchg dword ptr [s_vga_line_x1], eax
    shl ah, 1
    and ah, 0xf
    db 00ah, 0e4h    ; or ah, ah (WASM encodes it differently)
    jne short L_0001a1fb
    mov ah, 1
    inc edi
L_0001a1fb:
    out dx, ax
    xchg dword ptr [s_vga_line_x1], eax
    add esi, dword ptr [ebp - 8]
    dec ecx
    jne short L_0001a1d7
L_0001a209:
    mov dx, 0x3ce
    mov ax, 3
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_scroll_cols - scrolls the contents of the draw page sideways with latch copies (write mode 1, map mask
; 0xF, rep movsb over a whole page).
; Stack arg: v, pixels to scroll: forward copy for v >= 0, backward (std) for v < 0; v/4 bytes per plane.
; NOTE (original behaviour): the forward branch loads esi = v/4 without adding the page base, so it only works for
; the first page (possible original bug). No caller in the game except the dead wrappers gfx_scroll_cols /
; gfx_scroll_cols_back.
pf_video_scroll_cols:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov ecx, dword ptr [ebp + 8]
    cmp cx, 0
    jl short L_0001a269
    mov edi, dword ptr [s_vga_page_base]
    db 08bh, 0f1h    ; mov esi, ecx (WASM encodes it differently)
    shr esi, 2
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    mov ecx, dword ptr [s_vga_page_paragraphs]
    shl ecx, 4
    rep movsb
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0001a269:
    neg ecx
    mov edi, dword ptr [s_vga_page_base]
    mov eax, dword ptr [s_vga_page_paragraphs]
    shl eax, 4
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    dec edi
    shr ecx, 2
    db 08bh, 0f7h    ; mov esi, edi (WASM encodes it differently)
    db 02bh, 0f1h    ; sub esi, ecx (WASM encodes it differently)
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    std
    rep movsb
    cld
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_scroll_rows - moves whole scanlines of the draw page with latch copies (write mode 1).
; Stack args: rows (number of scanlines moved), offset (row offset; negative = copy backwards from the bottom with
; std). Each scanline is 80 bytes. Used only by the scroll wrappers gfx_scroll_rows_a / gfx_scroll_rows_b, which are
; not called by the game.
pf_video_scroll_rows:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 8]
    cmp dx, 0
    jl short L_0001a308
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
    call L_0001aea8
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    mov edi, dword ptr [s_vga_page_base]
    mov ebx, dword ptr [s_vga_row_bytes]
    mul ebx
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    cld
    rep movsb
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0001a308:
    neg edx
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
    call L_0001aea8
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    mov edx, dword ptr [s_vga_unused_45]
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    dec esi
    dec edi
    mov ebx, dword ptr [s_vga_row_bytes]
    mul ebx
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    std
    rep movsb
    cld
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_set_draw_page - selects the page that all drawing routines write to.
; Stack arg: page (0 or 1). Sets s_vga_draw_page and the draw base address 0xA0000 + page * page size. Callers:
; gfx_set_draw_page, gfx_set_mode.
pf_video_set_draw_page:
    enter 0, 0
    mov eax, dword ptr [ebp + 8]
    call L_0001aedc
    leave
    ret
    xchg ebx, ebx
; pf_video_show_page - makes a page the visible one.
; Stack arg: page. Loads the CRTC start address (registers 0Ch / 0Dh) with page * page size / 16 * 16 bytes and
; waits for the vertical retrace. Callers: gfx_set_show_page, gfx_set_mode.
pf_video_show_page:
    enter 0, 0
    push edx
    push ebx
    mov eax, dword ptr [ebp + 8]
    mov edx, dword ptr [s_vga_page_paragraphs]
    shr edx, 4
    mul edx
    db 08ah, 0f8h    ; mov bh, al (WASM encodes it differently)
    db 032h, 0dbh    ; xor bl, bl (WASM encodes it differently)
    call L_0001af64
    pop ebx
    pop edx
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_copy_page - copies the whole current draw page onto another page with latch copies (write mode 1: one
; read and one write move four pixels).
; Stack arg: destination page. Used for page flips and to duplicate a finished frame.
pf_video_copy_page:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 8]
    mov edx, dword ptr [s_vga_page_paragraphs]
    mul edx
    add eax, 0xa000
    shl eax, 4
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov esi, dword ptr [s_vga_page_base]
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    mov ecx, dword ptr [s_vga_page_paragraphs]
    shl cx, 4
    rep movsb
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_copy_rect - copies a rectangle from the current draw page to another page with latch copies.
; Stack args: destination page, source row, source column, destination row, destination column, rows, columns. The
; destination address is computed by temporarily switching the draw page to the destination and back. Callers:
; gfx_page_copy_region(_with_item), gfx_wipe_random_rows, credits_run.
pf_video_copy_rect:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0001aea8
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    add dword ptr [ebp + 0x20], ecx
    mov eax, dword ptr [ebp + 8]
    mov ah, byte ptr [s_vga_page]
    call L_0001aedc
    push dword ptr [s_vga_row_bytes]
    mov edx, dword ptr [ebp + 0x14]
    mov ecx, dword ptr [ebp + 0x18]
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    db 08ah, 0c4h    ; mov al, ah (WASM encodes it differently)
    call L_0001aedc
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    mov edx, dword ptr [ebp + 0x20]
    add edx, 3
    shr edx, 2
    mov eax, dword ptr [ebp + 0x1c]
    pop ebx
    db 02bh, 0dah    ; sub ebx, edx (WASM encodes it differently)
    push ebp
    mov ebp, dword ptr [s_vga_row_bytes]
    db 02bh, 0eah    ; sub ebp, edx (WASM encodes it differently)
    cld
L_0001a456:
    db 08bh, 0cah    ; mov ecx, edx (WASM encodes it differently)
    rep movsb
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    db 003h, 0f5h    ; add esi, ebp (WASM encodes it differently)
    dec eax
    jne short L_0001a456
    pop ebp
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; pf_video_set_split_row - sets the split-screen (line compare) scanline; 0xFF disables the split.
; Stack arg: row. Calls the CRTC helper below. Callers: gfx_set_mode, ui_msgbox.
pf_video_set_split_row:
    enter 0, 0
    push ecx
    mov ecx, dword ptr [ebp + 8]
    call L_0001af80
    pop ecx
    leave
    ret
; pf_video_read_rect - reads a rectangle of the draw page into memory, one plane after the other.
; Stack args: buffer, row, column, rows, columns. For each plane 0..3 (graphics controller read map select) every
; row contributes ceil((columns + phase) / 4) bytes, so the buffer is plane-major. Used by gfx_get_block (mouse
; cursor background, sprite grabbing, screen saves).
pf_video_read_rect:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov ebx, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x18]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    mov edi, dword ptr [ebp + 8]
    push ebx
    push esi
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08bh, 0d9h    ; mov ebx, ecx (WASM encodes it differently)
    call L_0001aea8
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    pop ebx
    db 003h, 0d9h    ; add ebx, ecx (WASM encodes it differently)
    db 08bh, 0d3h    ; mov edx, ebx (WASM encodes it differently)
    add edx, 3
    shr edx, 2
    pop ecx
    mov ebx, dword ptr [s_vga_row_bytes]
    db 02bh, 0dah    ; sub ebx, edx (WASM encodes it differently)
    cld
    mov ax, 4
L_0001a4c2:
    push ecx
    push esi
    push edx
    mov dx, 0x3ce
    out dx, ax
    pop edx
L_0001a4cc:
    push ecx
    db 08bh, 0cah    ; mov ecx, edx (WASM encodes it differently)
    rep movsb
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    pop ecx
    dec ecx
    jne short L_0001a4cc
    pop esi
    pop ecx
    inc ah
    cmp ah, 4
    jl short L_0001a4c2
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; pf_video_write_rect - writes a plane-major rectangle back to the draw page: the inverse of pf_video_read_rect,
; with the sequencer map mask rotated per plane.
; Stack args: buffer, row, column, rows, columns. Used by gfx_put_block (cursor background restore, screen restore).
pf_video_write_rect:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov ebx, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x18]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    mov edi, dword ptr [ebp + 8]
    push ebx
    push esi
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08bh, 0d9h    ; mov ebx, ecx (WASM encodes it differently)
    call L_0001aea8
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    xchg edi, esi
    pop ebx
    db 003h, 0d9h    ; add ebx, ecx (WASM encodes it differently)
    db 08bh, 0d3h    ; mov edx, ebx (WASM encodes it differently)
    add edx, 3
    shr edx, 2
    pop ecx
    mov ebx, dword ptr [s_vga_row_bytes]
    org 0c35h
    pop edi
    pop ecx
    pop edx
    dec edx
    je short L_0001a8ec
    rol ah, 1
    adc edi, 0
    push edx
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    pop edx
    jmp short L_0001a8b1
L_0001a8ec:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_blit_remap - draws sprite number n of a picture with every pixel translated through a 256-byte colour
; table; the key colour is skipped.
; Stack args: n, row, column, picture, table. SELF-MODIFYING: the table address is patched into the two "mov
; al,[ebx+imm32]" instructions on entry. Callers: gfx_draw_image_remap, gfx_draw_res_remap (tables for the light
; levels and damage tints).
pf_video_blit_remap:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 0x18]
    mov dword ptr [L_0001a97b], eax
    mov dword ptr [L_0001a9e2], eax
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    mov ebx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 0x14]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    shl ah, cl
    push eax
    movzx eax, word ptr [esi + 4]
    push eax
    movzx eax, byte ptr [esi + 6]
    push eax
    movzx eax, byte ptr [esi + 7]
    push eax
    movzx eax, word ptr [esi]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    pop ebx
    test bl, 0x80
    jne short L_0001a9a8
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    shr ebx, 1
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    cld
    mov dx, 0x3c4
    out dx, ax
    mov bh, 4
L_0001a967:
    push edi
    push ecx
    push ebx
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
L_0001a96e:
    db 08ah, 0cbh    ; mov cl, bl (WASM encodes it differently)
    shl cx, 1
    push bx
L_0001a975:
    lodsb
    movzx ebx, al
    db 08ah, 083h
L_0001a97b:
    db 078h, 056h, 034h, 012h
    stosb
    dec ecx
    jne short L_0001a975
    pop bx
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0001a96e
    pop ebx
    pop ecx
    pop edi
    dec bh
    je short L_0001a9a0
    rol ah, 1
    adc edi, 0
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    jmp short L_0001a967
L_0001a9a0:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0001a9a8:
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    mov bh, byte ptr [esi]
    inc esi
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_line_x1], ecx
    mov dx, 4
L_0001a9cb:
    push dx
    push cx
    push edi
    db 066h, 08bh, 0d1h    ; mov dx, cx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
L_0001a9d5:
    db 08ah, 0cbh    ; mov cl, bl (WASM encodes it differently)
L_0001a9d7:
    cmp byte ptr [esi], bh
    je short L_0001a9ed
    push ebx
    lodsb
    movzx ebx, al
    db 08ah, 083h
L_0001a9e2:
    db 078h, 056h, 034h, 012h
    stosb
    pop ebx
    dec ecx
    jne short L_0001a9d7
    jmp short L_0001a9f2
L_0001a9ed:
    inc edi
    inc esi
    dec ecx
    jne short L_0001a9d7
L_0001a9f2:
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec dx
    jne short L_0001a9d5
    mov ecx, dword ptr [s_vga_line_x1]
    pop edi
    pop cx
    pop dx
    dec dx
    je short L_0001aa18
    rol ah, 1
    adc edi, 0
    push edx
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    pop edx
    jmp short L_0001a9cb
L_0001aa18:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_blit_clip - draws sprite number n clipped by a clip record, plane by plane, skipping the key colour.
; Stack args: n, row, column, clip (six ints computed by gfx_draw_image_clip: bytes to skip at the start and end,
; visible rows, left and right column skips, visible columns), picture. Copies the clip record into the s_clip_*
; variables. SELF-MODIFYING: the key colour is patched into the compare. Caller: gfx_draw_image_clip.
pf_video_blit_clip:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edi, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x18]
    mov dword ptr [s_vga_blit_mode], 0
    mov dword ptr [s_vga_blit_d], 0
    mov eax, dword ptr [edi]
    shr eax, 2
    mov dword ptr [s_vga_line_x2], eax
    org 0baah
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    shr ebx, 1
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    cld
    mov dx, 0x3c4
    out dx, ax
    mov bh, 4
L_0001a85b:
    push edi
    push ecx
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
L_0001a85f:
    movzx ecx, bl
    shl ecx, 1
L_0001a864:
    lodsb
    db 02ch
L_0001a866:
    db 000h
    stosb
    dec ecx
    jne short L_0001a864
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0001a85f
    pop ecx
    pop edi
    dec bh
    je short L_0001a885
    rol ah, 1
    adc edi, 0
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    jmp short L_0001a85b
L_0001a885:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0001a88d:
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    mov bh, byte ptr [esi]
    inc esi
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_line_x1], ecx
    mov edx, 4
L_0001a8b1:
    push edx
    push ecx
    push edi
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
L_0001a8b6:
    movzx ecx, bl
L_0001a8b9:
    lodsb
    db 03ah, 0c7h    ; cmp al, bh (WASM encodes it differently)
    je short L_0001a8c6
    db 02ch
L_0001a8bf:
    db 000h
    stosb
    dec ecx
    jne short L_0001a8b9
    jmp short L_0001a8ca
L_0001a8c6:
    inc edi
    dec ecx
    jne short L_0001a8b9
L_0001a8ca:
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0001a8b6
    mov ecx, dword ptr [s_vga_line_x1]
    org 0b2ah
    pop edi
    pop dx
    dec dx
    je short L_0001a7e0
    rol ah, 1
    adc edi, 0
    push edx
    mov dx, 0x3c4
    out dx, ax
    pop edx
    jmp short L_0001a7a5
L_0001a7e0:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_blit_shaded - like pf_video_blit (key colour skipped) but subtracts a colour offset from every pixel:
; draws the sprite darker or lighter in palette steps.
; Stack args: n, row, column, picture, shade. SELF-MODIFYING: the shade is patched into the immediate of the "sub
; al,imm8" instructions. Callers: gfx_draw_image_mono, gfx_draw_res_mono (light level / sky shade).
pf_video_blit_shaded:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 0x18]
    mov byte ptr [L_0001a866], al
    mov byte ptr [L_0001a8bf], al
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    mov ebx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 0x14]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    shl ah, cl
    push eax
    movzx eax, word ptr [esi + 4]
    push eax
    movzx eax, byte ptr [esi + 6]
    push eax
    movzx eax, byte ptr [esi + 7]
    push eax
    movzx eax, word ptr [esi]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    pop ebx
    test bl, 0x80
    jne short L_0001a88d
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    org 0881h
    db 02bh, 0dah    ; sub ebx, edx (WASM encodes it differently)
    cld
    mov ax, 0x102
L_0001a528:
    push ecx
    push edi
    push edx
    mov dx, 0x3c4
    out dx, ax
    pop edx
L_0001a532:
    push ecx
    db 08bh, 0cah    ; mov ecx, edx (WASM encodes it differently)
    rep movsb
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    pop ecx
    dec ecx
    jne short L_0001a532
    pop edi
    pop ecx
    shl ah, 1
    cmp ah, 0x10
    jl short L_0001a528
    mov dx, 0x3c4
    mov ah, 0xff
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_sprite_data_size - size in bytes of the pixel data of n sprites.
; Stack args: n, w, h, 8 (factor), key. Result in eax: n * w * h * 8, plus n when the key colour is not 0xFF (one
; key byte per sprite). Callers: gfx_grab_sprite, res_sprite_load.
pf_video_sprite_data_size:
    enter 0, 0
    push edx
    mov eax, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 0x10]
    mul edx
    mov edx, dword ptr [ebp + 8]
    mul edx
    shl eax, 3
    cmp dword ptr [ebp + 0x18], 0xff
    je short L_0001a579
    add eax, dword ptr [ebp + 8]
L_0001a579:
    pop edx
    leave
    ret
; pf_video_sprite_store_chunky - stores one sprite from a chunky buffer (one byte per pixel) into a sprite record in
; plane-major layout.
; Stack args: index, key flag/colour, pixels, picture, count. Writes the key colour first when given, then
; distributes every group of four source pixels over the four planes (movsb x4 with the destination advancing by
; count/4 - 1 per plane). Callers: lzss_put_byte (picture row buffer), res_sprite_load.
pf_video_sprite_store_chunky:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov esi, dword ptr [ebp + 0x10]
    mov edi, dword ptr [ebp + 0x14]
    mov ecx, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 8]
    movzx eax, word ptr [edi]
    mul edx
    add eax, 8
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp + 0x18]
    cmp al, 0xff
    je short L_0001a5a5
    mov byte ptr [edi], al
    inc edi
L_0001a5a5:
    shr ecx, 2
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    dec eax
L_0001a5ab:
    db 08bh, 0dfh    ; mov ebx, edi (WASM encodes it differently)
    movsb
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    movsb
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    movsb
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    movsb
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    inc edi
    dec ecx
    jne short L_0001a5ab
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_sprite_mirror - mirrors sprite number n of a picture left to right in place.
; Stack args: n, picture. Reverses every row inside its plane and swaps plane 0 with plane 3 and plane 1 with plane
; 2 (two loops of xchg with one pointer walking backwards). Callers: gfx_mirror_picture, hud_draw_hand_button,
; inventory_draw_paper_doll.
pf_video_sprite_mirror:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov esi, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 8]
    movzx eax, word ptr [esi]
    mul edx
    add eax, 8
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov ax, word ptr [esi + 4]
    movzx dx, byte ptr [esi + 6]
    shl dl, 1
    mov bl, byte ptr [esi + 7]
    db 08bh, 0f7h    ; mov esi, edi (WASM encodes it differently)
    test bl, 0x80
    je short L_0001a5f9
    inc esi
L_0001a5f9:
    push ax
    push dx
    mul dx
    movzx ebx, ax
    pop dx
    pop ax
    push ebx
    push esi
    db 066h, 08bh, 0cbh    ; mov cx, bx (WASM encodes it differently)
    shl bx, 1
    db 066h, 003h, 0d9h    ; add bx, cx (WASM encodes it differently)
    db 066h, 08bh, 0cah    ; mov cx, dx (WASM encodes it differently)
    dec cx
    db 066h, 003h, 0d9h    ; add bx, cx (WASM encodes it differently)
    db 066h, 08bh, 0c8h    ; mov cx, ax (WASM encodes it differently)
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    push ax
L_0001a623:
    push cx
    db 066h, 08bh, 0cah    ; mov cx, dx (WASM encodes it differently)
L_0001a628:
    mov al, byte ptr [esi]
    xchg byte ptr [edi], al
    mov byte ptr [esi], al
    dec edi
    inc esi
    dec cx
    jne short L_0001a628
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    pop cx
    dec cx
    jne short L_0001a623
    pop ax
    pop esi
    pop ebx
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    db 066h, 08bh, 0cah    ; mov cx, dx (WASM encodes it differently)
    dec cx
    db 066h, 003h, 0d9h    ; add bx, cx (WASM encodes it differently)
    db 066h, 08bh, 0c8h    ; mov cx, ax (WASM encodes it differently)
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
L_0001a653:
    push cx
    db 066h, 08bh, 0cah    ; mov cx, dx (WASM encodes it differently)
L_0001a658:
    mov al, byte ptr [esi]
    xchg byte ptr [edi], al
    mov byte ptr [esi], al
    dec edi
    inc esi
    dec cx
    jne short L_0001a658
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    pop cx
    dec cx
    jne short L_0001a653
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_sprite_flip - flips sprite number n of a picture top to bottom in place.
; Stack args: n, picture. Per plane, swaps row i with row height-1-i (xchg with one pointer walking backwards by two
; rows per step). Caller: gfx_flip_picture.
pf_video_sprite_flip:
    enter 0x10, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov esi, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 8]
    movzx eax, word ptr [esi]
    mul edx
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    add edi, 8
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    movzx eax, word ptr [esi + 4]
    mov dword ptr [ebp - 4], eax
    movzx edx, byte ptr [esi + 6]
    mov dword ptr [ebp - 8], edx
    mov bl, byte ptr [esi + 7]
    db 08bh, 0f7h    ; mov esi, edi (WASM encodes it differently)
    mov dword ptr [ebp - 0x10], 4
    test bl, 0x80
    je short L_0001a6b3
    inc esi
L_0001a6b3:
    dec eax
    mul edx
    shl eax, 1
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov edx, dword ptr [ebp - 8]
    shl edx, 1
L_0001a6bf:
    push esi
    mov ecx, dword ptr [ebp - 4]
    shr ecx, 1
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
L_0001a6c9:
    push ecx
    db 08bh, 0cah    ; mov ecx, edx (WASM encodes it differently)
L_0001a6cc:
    mov al, byte ptr [esi]
    xchg byte ptr [edi], al
    mov byte ptr [esi], al
    inc edi
    inc esi
    dec ecx
    jne short L_0001a6cc
    pop ecx
    db 02bh, 0fah    ; sub edi, edx (WASM encodes it differently)
    db 02bh, 0fah    ; sub edi, edx (WASM encodes it differently)
    dec ecx
    jne short L_0001a6c9
    pop esi
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    db 003h, 0f2h    ; add esi, edx (WASM encodes it differently)
    dec dword ptr [ebp - 0x10]
    jne short L_0001a6bf
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_blit - draws sprite number n of a picture to the draw page.
; Stack args: n, row, column, picture (header: word +0 bytes per sprite, +4 rows, byte +6 width in 8-pixel units,
; byte +7 flags, bit 7 = sprite has a key colour byte, data from +8). Four plane passes (map mask 0x11 rotated) with
; rep movsw / movsb, or byte by byte skipping the key colour when flag bit 0x80 is set. Callers: gfx_draw_image,
; gfx_draw_res, gfx_draw_image_clip, title and manual screens.
pf_video_blit:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    mov ebx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 0x14]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    shl ah, cl
    push eax
    movzx eax, word ptr [esi + 4]
    push eax
    movzx eax, byte ptr [esi + 6]
    push eax
    movzx eax, byte ptr [esi + 7]
    push eax
    movzx eax, word ptr [esi]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    pop ebx
    test bl, 0x80
    jne short L_0001a781
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    shr ebx, 1
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    cld
    mov dx, 0x3c4
    out dx, ax
    mov bh, 4
L_0001a756:
    push edi
    push ecx
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
L_0001a75c:
    db 08ah, 0cbh    ; mov cl, bl (WASM encodes it differently)
    rep movsw
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0001a75c
    pop ecx
    pop edi
    dec bh
    je short L_0001a779
    rol ah, 1
    adc edi, 0
    mov dx, 0x3c4
    out dx, ax
    jmp short L_0001a756
L_0001a779:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0001a781:
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    cld
    mov bh, byte ptr [esi]
    inc esi
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_line_x1], ecx
    mov dx, 4
L_0001a7a5:
    push dx
    push edi
    db 066h, 08bh, 0d1h    ; mov dx, cx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
L_0001a7ad:
    db 08ah, 0cbh    ; mov cl, bl (WASM encodes it differently)
L_0001a7af:
    cmp byte ptr [esi], bh
    je short L_0001a7b9
    movsb
    dec ecx
    jne short L_0001a7af
    jmp short L_0001a7be
L_0001a7b9:
    inc edi
    inc esi
    dec ecx
    jne short L_0001a7af
L_0001a7be:
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec dx
    jne short L_0001a7ad
    mov ecx, dword ptr [s_vga_line_x1]
    org 01072h
    mov dword ptr [s_vga_blit_planes], 4
    pop ebx
    shr ebx, 2
    pop eax
    mov edx, dword ptr [s_vga_blit_d]
    cmp edx, 0
    je short L_0001ad37
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    dec edx
    dec dword ptr [s_vga_blit_planes]
    rol ah, 1
L_0001ad37:
    mov ecx, dword ptr [s_vga_line_dy]
    mov edx, dword ptr [s_vga_row_bytes]
    sub edx, dword ptr [s_vga_blit_b]
    sub edx, dword ptr [s_vga_blit_a]
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_line_x1], ecx
    mov edx, dword ptr [s_vga_blit_planes]
L_0001ad64:
    push edi
    push edx
    db 066h, 08bh, 0d1h    ; mov dx, cx (WASM encodes it differently)
    add esi, dword ptr [s_vga_line_x2]
L_0001ad6f:
    mov ecx, dword ptr [s_vga_blit_b]
    add esi, dword ptr [s_vga_blit_flag]
L_0001ad7b:
    db 080h, 03eh
L_0001ad7d:
    db 004h
    je short L_0001ad89
    lodsb
    db 02ch
L_0001ad82:
    db 003h
    stosb
    dec ecx
    jne short L_0001ad7b
    jmp short L_0001ad8e
L_0001ad89:
    inc edi
    inc esi
    dec ecx
    jne short L_0001ad7b
L_0001ad8e:
    mov ecx, dword ptr [s_vga_blit_a]
    db 003h, 0f9h    ; add edi, ecx (WASM encodes it differently)
    db 003h, 0f1h    ; add esi, ecx (WASM encodes it differently)
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0001ad6f
    mov ecx, dword ptr [s_vga_line_x1]
    pop edx
    pop edi
    add esi, dword ptr [s_vga_line_dx]
    dec edx
    je short L_0001ae03
    rol ah, 1
    jae short L_0001adf4
    inc edi
    cmp dword ptr [s_vga_blit_flag], 0
    je short L_0001addd
    dec dword ptr [s_vga_blit_flag]
    dec ebp
    dec edi
    cmp dword ptr [s_vga_blit_mode], 0
    je short L_0001add5
    inc dword ptr [s_vga_blit_a]
    jmp short L_0001adf4
L_0001add5:
    inc dword ptr [s_vga_blit_b]
    jmp short L_0001adf4
L_0001addd:
    cmp dword ptr [s_vga_blit_mode], 0
    je short L_0001adf4
    inc dword ptr [s_vga_blit_a]
    dec dword ptr [s_vga_blit_b]
    org 0f95h
    mov edi, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x18]
    mov eax, dword ptr [edi]
    shr eax, 2
    mov dword ptr [s_vga_line_x2], eax
    mov eax, dword ptr [edi + 4]
    shr eax, 2
    mov dword ptr [s_vga_line_dx], eax
    mov eax, dword ptr [edi + 8]
    mov dword ptr [s_vga_line_dy], eax
    mov eax, dword ptr [edi + 0xc]
    add eax, 3
    shr eax, 2
    mov dword ptr [s_vga_blit_flag], eax
    mov eax, dword ptr [edi + 0x10]
    and eax, 3
    mov dword ptr [s_vga_blit_c], eax
    mov eax, dword ptr [edi + 0x10]
    cmp eax, 0
    je short L_0001ac86
    mov dword ptr [s_vga_blit_mode], 1
    shr eax, 2
L_0001ac86:
    mov dword ptr [s_vga_blit_a], eax
    mov eax, dword ptr [edi + 0x14]
    add eax, dword ptr [s_vga_blit_c]
    shr eax, 2
    jne short L_0001acbf
    mov eax, 1
    cmp dword ptr [s_vga_blit_mode], 1
    je short L_0001acbf
    mov eax, 4
    sub eax, dword ptr [edi + 0x14]
    mov dword ptr [s_vga_blit_d], eax
    dec dword ptr [s_vga_blit_flag]
    mov eax, 1
L_0001acbf:
    mov dword ptr [s_vga_blit_b], eax
    mov eax, dword ptr [edi + 0xc]
    and eax, 3
    mov dword ptr [s_vga_blit_c], eax
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    add ecx, 4
    sub ecx, dword ptr [s_vga_blit_c]
    and ecx, 3
    shl ah, cl
    push eax
    movzx eax, word ptr [esi]
    push eax
    mov cl, byte ptr [esi + 7]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    mov dh, 0xff
    test cl, 0x80
    jne short L_0001ad09
    jmp short L_0001ad0c
L_0001ad09:
    mov dh, byte ptr [esi]
    inc esi
L_0001ad0c:
    mov byte ptr [L_0001ad7d], dh
    org 0f58h
    je short L_0001ac07
L_0001abfa:
    push edx
    mov dx, 0x3c4
    out dx, ax
    pop edx
    jmp near ptr L_0001ab6e
L_0001ac07:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; pf_video_blit_shaded_clip - clipped variant of pf_video_blit_shaded: clip record (see pf_video_blit_clip) plus a
; colour offset subtracted from every pixel.
; Stack args: n, row, column, clip, picture, shade. SELF-MODIFYING: the shade is patched into the "sub al,imm8"
; instructions. Caller: gfx_draw_image_mono_clip.
pf_video_blit_shaded_clip:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 0x1c]
    mov byte ptr [L_0001ad82], al
    org 0e54h
    and ecx, 3
    rol ah, cl
    push eax
    movzx eax, word ptr [esi]
    push eax
    mov cl, byte ptr [esi + 7]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    mov dh, 0xff
    test cl, 0x80
    jne short L_0001ab11
    jmp short L_0001ab14
L_0001ab11:
    mov dh, byte ptr [esi]
    inc esi
L_0001ab14:
    mov byte ptr [L_0001ab86], dh
    org 0f81h
    mov dword ptr [s_vga_blit_mode], 0
    mov dword ptr [s_vga_blit_d], 0
    org 0e7ah
    mov dword ptr [s_vga_blit_planes], 4
    pop ebx
    shr ebx, 2
    pop eax
    mov edx, dword ptr [s_vga_blit_d]
L_0001ab2f:
    cmp edx, 0
    je short L_0001ab41
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    dec edx
    dec dword ptr [s_vga_blit_planes]
    rol ah, 1
    jmp short L_0001ab2f
L_0001ab41:
    mov ecx, dword ptr [s_vga_line_dy]
    mov edx, dword ptr [s_vga_row_bytes]
    sub edx, dword ptr [s_vga_blit_b]
    sub edx, dword ptr [s_vga_blit_a]
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_line_x1], ecx
    mov edx, dword ptr [s_vga_blit_planes]
L_0001ab6e:
    push edi
    push edx
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
    add esi, dword ptr [s_vga_line_x2]
L_0001ab78:
    mov ecx, dword ptr [s_vga_blit_b]
    add esi, dword ptr [s_vga_blit_flag]
L_0001ab84:
    db 080h, 03eh
L_0001ab86:
    db 004h
    je short L_0001ab8f
    movsb
    dec ecx
    jne short L_0001ab84
    jmp short L_0001ab94
L_0001ab8f:
    inc edi
    inc esi
    dec ecx
    jne short L_0001ab84
L_0001ab94:
    mov ecx, dword ptr [s_vga_blit_a]
    db 003h, 0f9h    ; add edi, ecx (WASM encodes it differently)
    db 003h, 0f1h    ; add esi, ecx (WASM encodes it differently)
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0001ab78
    mov ecx, dword ptr [s_vga_line_x1]
    pop edx
    pop edi
    add esi, dword ptr [s_vga_line_dx]
    dec edx
    je short L_0001ac07
    rol ah, 1
    jae short L_0001abfa
    inc edi
    cmp dword ptr [s_vga_blit_flag], 0
    je short L_0001abe3
    dec dword ptr [s_vga_blit_flag]
    dec ebp
    dec edi
    cmp dword ptr [s_vga_blit_mode], 0
    je short L_0001abdb
    inc dword ptr [s_vga_blit_a]
    jmp short L_0001abfa
L_0001abdb:
    inc dword ptr [s_vga_blit_b]
    jmp short L_0001abfa
L_0001abe3:
    cmp dword ptr [s_vga_blit_mode], 0
    je short L_0001abfa
    inc dword ptr [s_vga_blit_a]
    dec dword ptr [s_vga_blit_b]
    org 0dadh
    mov eax, dword ptr [edi + 4]
    shr eax, 2
    mov dword ptr [s_vga_line_dx], eax
    mov eax, dword ptr [edi + 8]
    mov dword ptr [s_vga_line_dy], eax
    mov eax, dword ptr [edi + 0xc]
    add eax, 3
    shr eax, 2
    mov dword ptr [s_vga_blit_flag], eax
    mov eax, dword ptr [edi + 0x10]
    and eax, 3
    mov dword ptr [s_vga_blit_c], eax
    mov eax, dword ptr [edi + 0x10]
    cmp eax, 0
    je short L_0001aa8e
    mov dword ptr [s_vga_blit_mode], 1
    shr eax, 2
L_0001aa8e:
    mov dword ptr [s_vga_blit_a], eax
    mov eax, dword ptr [edi + 0x14]
    add eax, dword ptr [s_vga_blit_c]
    shr eax, 2
    jne short L_0001aac7
    mov eax, 1
    cmp dword ptr [s_vga_blit_mode], 1
    je short L_0001aac7
    mov eax, 4
    sub eax, dword ptr [edi + 0x14]
    mov dword ptr [s_vga_blit_d], eax
    dec dword ptr [s_vga_blit_flag]
    mov eax, 1
L_0001aac7:
    mov dword ptr [s_vga_blit_b], eax
    mov eax, dword ptr [edi + 0xc]
    and eax, 3
    mov dword ptr [s_vga_blit_c], eax
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0001aea8
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    add ecx, 4
    sub ecx, dword ptr [s_vga_blit_c]
    org 01152h
    je short L_0001ae03
L_0001adf4:
    push edx
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    pop edx
    jmp near ptr L_0001ad64
L_0001ae03:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; pf_video_sprite_remap - recolours sprite number n of a picture in place through a 256-byte table (xlatb), leaving the
; key colour untouched when the picture has one (flag 0x80).
; Stack args: n, table, picture. Callers: gfx_remap_picture, front_recolour_cursor, spellbook_draw_list,
; spellbook_leave_palette.
pf_video_sprite_remap:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov esi, dword ptr [ebp + 0x10]
    mov ebx, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 8]
    movzx eax, word ptr [esi]
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mul edx
    add eax, 8
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov al, byte ptr [esi + 7]
    test al, 0x80
    je short L_0001ae4a
    mov ah, byte ptr [edi]
    inc edi
L_0001ae36:
    mov al, byte ptr [edi]
    db 03ah, 0c4h    ; cmp al, ah (WASM encodes it differently)
    je short L_0001ae3f
    db 0d7h    ; xlatb  (not transcribed)
    mov byte ptr [edi], al
L_0001ae3f:
    inc edi
    dec ecx
    jne short L_0001ae36
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0001ae4a:
    mov al, byte ptr [edi]
    db 0d7h    ; xlatb  (not transcribed)
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne short L_0001ae4a
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov ebx, dword ptr [ebp + 0xc]
    movzx eax, word ptr [esi]
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mul edx
    add eax, 8
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov al, byte ptr [esi + 7]
    test al, 0x80
    je short L_0001ae95
    mov ah, byte ptr [edi]
    inc edi
L_0001ae80:
    mov al, byte ptr [edi]
    db 03ah, 0c4h    ; cmp al, ah (WASM encodes it differently)
    je short L_0001ae8a
    db 02ah, 0c3h    ; sub al, bl (WASM encodes it differently)
    mov byte ptr [edi], al
L_0001ae8a:
    inc edi
    dec ecx
    jne short L_0001ae80
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0001ae95:
    mov al, byte ptr [edi]
    db 02ah, 0c3h    ; sub al, bl (WASM encodes it differently)
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne short L_0001ae95
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; Local helper (register call): pixel address of (row, column). In: edx = row, ecx = column. Out: ebx = draw base +
; row * 80 + column / 4 (rows shifted by the two shift counts s_vga_row_shift_a/b, 4 and 2, so that the same code
; serves both page layouts), ecx = column & 3 = the plane of the pixel. Preserves everything else. Also used by the
; scaled blitters of a1c7a0.asm.
L_0001aea8:
pf_video_pixel_address:
    push esi
    push eax
    mov ebx, 0
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08bh, 0f1h    ; mov esi, ecx (WASM encodes it differently)
    mov ecx, dword ptr [s_vga_row_shift_a]
    shl eax, cl
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov ecx, dword ptr [s_vga_row_shift_b]
    shl eax, cl
    db 003h, 0d8h    ; add ebx, eax (WASM encodes it differently)
    db 08bh, 0c6h    ; mov eax, esi (WASM encodes it differently)
    shr eax, 2
    db 003h, 0d8h    ; add ebx, eax (WASM encodes it differently)
    db 08bh, 0ceh    ; mov ecx, esi (WASM encodes it differently)
    and ecx, 3
    add ebx, dword ptr [s_vga_page_base]
    pop eax
    pop esi
    ret
; Local helper (register call): sets the draw page. In: eax = page (low byte). Stores it in s_vga_draw_page and
; computes s_vga_draw_base = 0xA0000 + page * page size.
L_0001aedc:
    push eax
    push edx
    and eax, 0xff
    mov dword ptr [s_vga_page], eax
    mov eax, dword ptr [s_vga_page]
    mov edx, dword ptr [s_vga_page_paragraphs]
    mul edx
    add eax, 0xa000
    shl eax, 4
    mov dword ptr [s_vga_page_base], eax
    pop edx
    pop eax
    ret
    xchg ebx, ebx
    nop
; Local helper: clears the whole video memory (0x10000 dwords at 0xA0000, all planes) unless s_vga_keep_screen is
; set. Registers preserved.
L_0001af08:
    cmp dword ptr [s_vga_noclear], 0
    jne short L_0001af33
    push edi
    push ecx
    push edx
    mov dx, 0x3c4
    mov ah, 0xf
    mov al, 2
    out dx, ax
    mov edi, 0xa0000
    mov eax, 0
    mov ecx, 0x4000
    cld
    rep stosd
    pop edx
    pop ecx
    pop edi
L_0001af33:
    ret
; Local helper: waits for the next vertical retrace: first until any running retrace ends, then until the next one
; starts (port 3DAh bit 3). A second, unlabelled copy that waits for the end of the retrace follows directly after
; the ret; nothing calls it. Registers preserved.
L_0001af34:
    push dx
    push ax
    mov dx, 0x3da
L_0001af3c:
    in al, dx
    test al, 8
    jne short L_0001af3c
L_0001af41:
    in al, dx
    test al, 8
    je short L_0001af41
    pop ax
    pop dx
    ret
    nop
    push dx
    push ax
    mov dx, 0x3da
L_0001af54:
    in al, dx
    test al, 8
    je short L_0001af54
L_0001af59:
    in al, dx
    test al, 8
    jne short L_0001af59
    pop ax
    pop dx
    ret
    nop
; Local helper (register call): sets the CRTC start address. In: bh:bl = new start address (high:low, registers 0Ch
; / 0Dh); interrupts are disabled around the register writes, then waits for the retrace.
L_0001af64:
    push edx
    push ebx
    cli
    mov dx, 0x3d4
    db 08ah, 0e7h    ; mov ah, bh (WASM encodes it differently)
    mov al, 0xc
    out dx, ax
    db 08ah, 0e3h    ; mov ah, bl (WASM encodes it differently)
    inc al
    out dx, ax
    sti
    call L_0001af34
    pop ebx
    pop edx
    ret
; Local helper (register call): sets the split-screen row. In: ecx = row (0xFF = off). Stores it in s_vga_split_row,
; waits for the retrace and programs the line compare register (CRTC 18h) with its overflow bits in CRTC 7 (bit 4)
; and CRTC 9 (bit 6).
L_0001af80:
    push edx
    push ecx
    push ebx
    mov dword ptr [s_vga_split_line], ecx
    call L_0001af34
    mov dx, 0x3d4
    db 066h, 08bh, 0c1h    ; mov ax, cx (WASM encodes it differently)
    shl ax, 1
    db 08ah, 0fch    ; mov bh, ah (WASM encodes it differently)
    db 08ah, 0dfh    ; mov bl, bh (WASM encodes it differently)
    and bx, 0x201
    mov cl, 4
    shl bx, cl
    shl bh, 1
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    mov al, 0x18
    out dx, ax
    mov al, 7
    out dx, al
    inc dx
    in al, dx
    dec dx
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    and ah, 0xef
    db 00ah, 0e3h    ; or ah, bl (WASM encodes it differently)
    mov al, 7
    out dx, ax
    mov al, 9
    out dx, al
    inc dx
    in al, dx
    dec dx
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    and ah, 0xbf
    db 00ah, 0e7h    ; or ah, bh (WASM encodes it differently)
    mov al, 9
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    ret
_TEXT ends
end
; @fragment CODE2:a39922:1
; a39922.asm - CODE.2 assembler module: the VGA mode-X video primitives (4920 bytes of code).
; Entry points: pf_video_* (mode set, fill, line, palette, page handling, rectangle copy and read/write, sprite
; blits) and pf_video_sprite_* helpers (size, store, mirror, flip, remap); called from the C graphics layer (gfx_*,
; hud_*, cine_*). CODE.1 twin: a19ca0.asm.
; Video primitives of the game: all drawing goes to the 320x400 (or 320x200) unchained VGA mode X. A pixel (row,
; column) lives in plane column & 3 at byte row * 80 + column / 4 of the page; pages are 0x8000 (400 rows) or 0x4000
; (200 rows) bytes apart from 0xA0000. Almost all routines take their arguments on the stack, save the registers
; they use, and return nothing; g_vga_state holds the current raster operation byte. The draw base and page size
; live in the s_vga_* variables of the data block above. Functions that copy page to page use the VGA latches (write
; mode 1), the others select planes through the sequencer map mask (port 3C4h index 2) and the graphics controller
; read map select (3CEh index 4).
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
_DATA segment dword public use32 'DATA'
public g_vga_state
g_vga_state label byte
    db 000h    ; 0005efe0  .
s_vga_keep_screen label byte
    db 000h, 000h, 000h, 000h    ; 0005efe1  ....
s_vga_mode label byte
    db 000h, 000h, 000h, 000h    ; 0005efe5  ....
s_vga_draw_page label byte
    db 000h, 000h, 000h, 000h    ; 0005efe9  ....
s_vga_row_shift_a label byte
    db 000h, 000h, 000h, 000h    ; 0005efed  ....
s_vga_row_shift_b label byte
    db 000h, 000h, 000h, 000h    ; 0005eff1  ....
s_vga_split_row label byte
    db 000h, 000h, 000h, 000h    ; 0005eff5  ....
s_vga_row_bytes label byte
    db 000h, 000h, 000h, 000h    ; 0005eff9  ....
s_vga_rows label byte
    db 000h, 000h, 000h, 000h    ; 0005effd  ....
s_vga_draw_base label byte
    db 000h, 000h, 000h, 000h    ; 0005f001  ....
s_vga_page_size_div16 label byte
    db 000h, 000h, 000h, 000h    ; 0005f005  ....
s_vga_scratch label byte
    db 000h, 000h, 000h, 000h    ; 0005f009  ....
s_clip_skip_head label byte
    db 000h, 000h, 000h, 000h    ; 0005f00d  ....
s_clip_skip_tail label byte
    db 000h, 000h, 000h, 000h    ; 0005f011  ....
s_clip_rows label byte
    db 000h, 000h, 000h, 000h    ; 0005f015  ....
s_clip_left_bytes label byte
    db 000h, 000h, 000h, 000h    ; 0005f019  ....
s_clip_right_bytes label byte
    db 000h, 000h, 000h, 000h    ; 0005f01d  ....
s_clip_cols label byte
    db 000h, 000h, 000h, 000h    ; 0005f021  ....
s_clip_phase label byte
    db 000h, 000h, 000h, 000h    ; 0005f025  ....
s_clip_partial_flag label byte
    db 000h, 000h, 000h, 000h    ; 0005f029  ....
s_clip_planes_skipped label byte
    db 000h, 000h, 000h, 000h    ; 0005f02d  ....
s_clip_plane_count label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 0005f031  .......
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public pf_video_set_mode
public pf_video_set_text_mode
public pf_video_put_pixel
public pf_video_fill_rect
public pf_video_set_palette
public pf_video_draw_line
public pf_video_scroll_cols
public pf_video_scroll_rows
public pf_video_set_draw_page
public pf_video_show_page
public pf_video_copy_page
public pf_video_copy_rect
public pf_video_set_split_row
public pf_video_read_rect
public pf_video_write_rect
public pf_video_sprite_data_size
public pf_video_sprite_store_chunky
public pf_video_sprite_mirror
public pf_video_sprite_flip
public pf_video_blit
public pf_video_blit_shaded
public pf_video_blit_remap
public pf_video_blit_clip
public pf_video_blit_shaded_clip
public pf_video_sprite_remap
; pf_video_set_mode - switches the VGA into unchained 256-colour "mode X".
; Stack args: mode (1 = 320x200 with 16 KB pages, 3 = 320x400 with 32 KB pages; bit 7 = keep the screen contents
; instead of clearing the video memory), info (pointer to the video info record). Sets BIOS mode 13h (unless already
; active), turns chain-4 off and word/dword addressing off (sequencer index 4, graphics controller index 5/6, CRTC
; 9, 14h, 17h), resets draw page, start address, split row (0xff = off) and the module state (s_vga_*), and fills
; the info record: byte +1 = 2, word +3 = rows (200 or 400), word +5 = columns (320). Result: 0x0d.
; Caller: gfx_set_mode.
pf_video_set_mode:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [s_vga_keep_screen], eax
    and dword ptr [s_vga_keep_screen], 0x80
    and eax, 0x7f
    mov dword ptr [s_vga_mode], eax
    mov dword ptr [s_vga_split_row], 0xc8
    mov dword ptr [s_vga_row_bytes], 0x50
    mov dword ptr [s_vga_draw_base], 0xa0000
    mov dword ptr [s_vga_draw_page], 0
    mov byte ptr [g_vga_state], 0
    mov dword ptr [s_vga_page_size_div16], 0x400
    mov dword ptr [s_vga_row_shift_a], 4
    mov dword ptr [s_vga_row_shift_b], 2
    call L_0003ab98
    cmp dword ptr [s_vga_mode], 3
    jne short L_000399b8
    mov dword ptr [s_vga_page_size_div16], 0x800
L_000399b8:
    mov ah, 0xf
    int 0x10
    cmp al, 0x13
    je short L_000399c6
    mov ax, 0x13
    int 0x10
L_000399c6:
    mov dx, 0x3ce
    mov ah, byte ptr [g_vga_state]
    mov al, 3
    out dx, ax
    mov dx, 0x3c4
    mov al, 4
    out dx, al
    inc dx
    in al, dx
    and al, 0xf7
    or al, 4
    out dx, al
    mov dx, 0x3ce
    mov al, 5
    out dx, al
    inc dx
    in al, dx
    and al, 0xef
    out dx, al
    dec dx
    mov al, 6
    out dx, al
    inc dx
    in al, dx
    and al, 0xfd
    out dx, al
    call L_0003ab98
    mov dx, 0x3d4
    mov al, 9
    out dx, al
    inc dx
    in al, dx
    cmp dword ptr [s_vga_mode], 3
    jne short L_00039a17
    and al, 0xe0
    jmp short L_00039a19
L_00039a17:
    mov al, 0x41
L_00039a19:
    out dx, al
    dec dx
    mov al, 0x14
    out dx, al
    inc dx
    in al, dx
    and al, 0xbf
    out dx, al
    dec dx
    mov al, 0x17
    out dx, al
    inc dx
    in al, dx
    or al, 0x40
    out dx, al
    db 033h, 0dbh    ; xor ebx, ebx (WASM encodes it differently)
    call L_0003abf4
    mov ecx, 0xff
    call L_0003ac10
    mov ebx, 0xc8
    mov ecx, 0x140
    cmp dword ptr [s_vga_mode], 3
    jne short L_00039a56
    shl ebx, 1
L_00039a56:
    mov dword ptr [s_vga_rows], ebx
    mov ax, 0x20d
    mov dword ptr [s_vga_keep_screen], 0
    mov edi, dword ptr [ebp + 0xc]
    mov byte ptr [edi + 1], ah
    mov word ptr [edi + 3], bx
    mov word ptr [edi + 5], cx
    and eax, 0xff
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_set_text_mode - returns to BIOS text mode 3 (int 10h AX = 3) after clearing the video memory (unless the
; keep-screen flag is set).
; No args. Caller: gfx_set_mode (mode 0xff).
pf_video_set_text_mode:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    call L_0003ab98
    mov ax, 3
    int 0x10
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
    jmp short L_00039b1c
    xchg ebx, ebx
; pf_video_put_pixel - writes one pixel with the current raster operation.
; Stack args: row, column, colour. The address and plane come from the pixel-address helper; the plane is selected
; for reading (graphics controller index 4) and writing (sequencer map mask 1 << plane), the raster operation byte
; g_vga_state is applied and the byte stored. Caller: cine_draw_delta_picture.
pf_video_put_pixel:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    call L_0003ab38
    mov dx, 0x3ce
    db 08ah, 0e1h    ; mov ah, cl (WASM encodes it differently)
    mov al, 4
    out dx, ax
    mov ah, 1
    shl ah, cl
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    mov dx, 0x3ce
    mov ah, byte ptr [g_vga_state]
    mov al, 3
    out dx, ax
    mov al, byte ptr [ebx]
    mov eax, dword ptr [ebp + 0x10]
    mov byte ptr [ebx], al
    mov ax, 3
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    call L_0003ab38
    db 08ah, 0e1h    ; mov ah, cl (WASM encodes it differently)
    mov al, 4
    mov dx, 0x3ce
    out dx, ax
    mov al, byte ptr [ebx]
    db 032h, 0e4h    ; xor ah, ah (WASM encodes it differently)
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
L_00039b1c:
    enter 0, 0
    push ebx
    mov ebx, dword ptr [ebp + 8]
    mov al, byte ptr cs:[ebx + L_00039b33]
    mov byte ptr [g_vga_state], al
    pop ebx
    leave
    ret
L_00039b33:
    add byte ptr [eax], cl
    adc byte ptr [eax], bl
L_00039b37:
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_fill_rect - fills a rectangle of the draw page with one colour.
; Stack args: row, column, rows, columns, colour. Edge columns that do not fill a whole 4-pixel byte use masked
; stores (masks 0xF << phase on the left, shifted on the right); the middle bytes are stored on all four planes at
; once (map mask 0xFF, rep stosw / stosb). With a raster operation other than replace every byte is read, combined
; and written back instead.
; Callers: many (screen clears, HUD panels, cut scenes, credits).
pf_video_fill_rect:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    mov ebx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 0x14]
    mov eax, dword ptr [ebp + 0x18]
    cmp ebx, 0
    jle short L_00039b37
    cmp esi, 0
    jle short L_00039b37
    push eax
    push ebx
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08bh, 0d9h    ; mov ebx, ecx (WASM encodes it differently)
    call L_0003ab38
    mov dh, 0xf
    shl dh, cl
    db 032h, 0edh    ; xor ch, ch (WASM encodes it differently)
    dec esi
    xor cl, 3
    db 02bh, 0f1h    ; sub esi, ecx (WASM encodes it differently)
    jbe short L_00039b91
    dec esi
    db 08bh, 0ceh    ; mov ecx, esi (WASM encodes it differently)
    and ecx, 3
    db 02bh, 0f1h    ; sub esi, ecx (WASM encodes it differently)
    xor cl, 3
    mov dl, 0xf0
    sar dl, cl
    not dl
    shr esi, 2
    jmp short L_00039ba5
L_00039b91:
    add esi, 3
    db 08bh, 0ceh    ; mov ecx, esi (WASM encodes it differently)
    xor cl, 3
    mov dl, 0xf0
    sar dl, cl
    not dl
    db 022h, 0f2h    ; and dh, dl (WASM encodes it differently)
    db 032h, 0d2h    ; xor dl, dl (WASM encodes it differently)
    db 033h, 0f6h    ; xor esi, esi (WASM encodes it differently)
L_00039ba5:
    mov edi, dword ptr [s_vga_row_bytes]
    db 02bh, 0feh    ; sub edi, esi (WASM encodes it differently)
    dec edi
    cmp dl, 0
    je short L_00039bb5
    dec di
L_00039bb5:
    pop ecx
    push edx
    mov dx, 0x3ce
    mov ah, byte ptr [g_vga_state]
    mov al, 3
    out dx, ax
    cmp ah, 0
    je short L_00039c40
    pop edx
    pop eax
    push ebp
    db 08bh, 0e9h    ; mov ebp, ecx (WASM encodes it differently)
    db 08ah, 0e8h    ; mov ch, al (WASM encodes it differently)
L_00039bd1:
    push edx
    db 066h, 08bh, 0c2h    ; mov ax, dx (WASM encodes it differently)
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    mov ah, byte ptr [ebx]
    mov byte ptr [ebx], ch
    inc ebx
    cmp esi, 0
    je short L_00039bf8
    mov ax, 0xff02
    out dx, ax
    db 08bh, 0c6h    ; mov eax, esi (WASM encodes it differently)
L_00039bef:
    mov ah, byte ptr [ebx]
    mov byte ptr [ebx], ch
    inc ebx
    dec al
    jne short L_00039bef
L_00039bf8:
    pop edx
    cmp dl, 0
    je short L_00039c11
    push edx
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    mov ah, byte ptr [ebx]
    mov byte ptr [ebx], ch
    inc ebx
    pop edx
L_00039c11:
    db 003h, 0dfh    ; add ebx, edi (WASM encodes it differently)
    dec ebp
    jne short L_00039bd1
    pop ebp
    mov dx, 0x3ce
    mov ax, 3
    out dx, ax
    jmp short L_00039c97
    nop
L_00039c24:
    db 08bh, 0e8h    ; mov ebp, eax (WASM encodes it differently)
    mov ax, 0xff02
    out dx, ax
    mov eax, dword ptr [s_vga_row_bytes]
    org 03d9h
    mov ecx, dword ptr [ebp + 0x14]
    sub ecx, dword ptr [ebp + 0xc]
    je short L_00039d84
    jns short L_00039d27
    neg ecx
    mov ebx, dword ptr [ebp + 0x14]
    xchg dword ptr [ebp + 0xc], ebx
    mov dword ptr [ebp + 0x14], ebx
    mov ebx, dword ptr [ebp + 0x10]
    xchg dword ptr [ebp + 8], ebx
    mov dword ptr [ebp + 0x10], ebx
L_00039d27:
    mov ebx, dword ptr [ebp + 0x10]
    sub ebx, dword ptr [ebp + 8]
    je near ptr L_00039dc0
    jns short L_00039d39
    neg ebx
    neg esi
L_00039d39:
    push esi
    mov dword ptr [ebp - 0xc], offset L_00039e2c
    db 03bh, 0d9h    ; cmp ebx, ecx (WASM encodes it differently)
    jle short L_00039d4e
    mov dword ptr [ebp - 0xc], offset L_00039e64
    xchg ecx, ebx
L_00039d4e:
    shl ebx, 1
    mov dword ptr [ebp - 4], ebx
    db 02bh, 0d9h    ; sub ebx, ecx (WASM encodes it differently)
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    db 02bh, 0d9h    ; sub ebx, ecx (WASM encodes it differently)
    mov dword ptr [ebp - 8], ebx
    push ecx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov al, 2
    mov ah, 1
    shl ah, cl
    mov dx, 0x3c4
    out dx, ax
    pop ecx
    inc ecx
    pop ebx
    xchg dword ptr [s_vga_scratch], eax
    org 0301h
    mul esi
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    shr ecx, 1
    db 08bh, 0c5h    ; mov eax, ebp (WASM encodes it differently)
    rep stosw
    pop ebp
    jmp short L_00039c97
    nop
L_00039c40:
    pop edx
    pop eax
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    push ebp
    xchg ecx, esi
    db 08bh, 0efh    ; mov ebp, edi (WASM encodes it differently)
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    db 08bh, 0dah    ; mov ebx, edx (WASM encodes it differently)
    mov dx, 0x3c4
    db 00bh, 0edh    ; or ebp, ebp (WASM encodes it differently)
    jne short L_00039c5d
    cmp ebx, 0xf0f
    je short L_00039c24
L_00039c5d:
    push esi
    push ecx
    db 08bh, 0f0h    ; mov esi, eax (WASM encodes it differently)
    db 08ah, 0e7h    ; mov ah, bh (WASM encodes it differently)
    mov al, 2
    out dx, ax
    db 08bh, 0c6h    ; mov eax, esi (WASM encodes it differently)
    stosb
    mov ax, 0xff02
    out dx, ax
    db 066h, 08bh, 0c6h    ; mov ax, si (WASM encodes it differently)
    cmp ecx, 0
    je short L_00039c81
    shr ecx, 1
    rep stosw
    db 013h, 0c9h    ; adc ecx, ecx (WASM encodes it differently)
    rep stosb
L_00039c81:
    cmp bl, 0
    je short L_00039c8f
    db 08ah, 0e3h    ; mov ah, bl (WASM encodes it differently)
    mov al, 2
    out dx, ax
    db 08bh, 0c6h    ; mov eax, esi (WASM encodes it differently)
    stosb
L_00039c8f:
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    pop ecx
    pop esi
    dec esi
    jne short L_00039c5d
    pop ebp
L_00039c97:
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_set_palette - loads a block of the VGA DAC.
; Stack args: palette (pointer to 6-bit RGB triples), first (first colour index), count (number of BYTES, 3 per
; colour). Writes the index to port 3C8h and the data to 3C9h with rep outsb, in blocks of 0xC0 bytes (64 colours)
; with a wait for the vertical retrace before each block to avoid snow. Callers: gfx_set_palette (whole palette,
; count 0x300), gfx_set_palette_range.
pf_video_set_palette:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 8]
    mov dx, 0x3c8
    out dx, al
    mov dx, 0x3c9
    db 08bh, 0d9h    ; mov ebx, ecx (WASM encodes it differently)
L_00039cbd:
    call L_0003abc4
    cmp ebx, 0xc0
    jle short L_00039cd9
    mov ecx, 0xc0
    rep outsb
    sub ebx, 0xc0
    jmp short L_00039cbd
L_00039cd9:
    cmp ebx, 0
    je short L_00039ce2
    db 08bh, 0cbh    ; mov ecx, ebx (WASM encodes it differently)
    rep outsb
L_00039ce2:
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_draw_line - draws a line with a Bresenham stepper.
; Stack args: row0, column0, row1, column1, colour. Dispatches on the major axis (x-major / y-major loops with the
; error terms in the frame); the plane mask is rotated per pixel on x steps. Vertical lines (dx = 0) use one map
; mask per column; horizontal lines (dy = 0) store whole bytes with edge masks. Callers: gfx_hline, gfx_vline,
; automap_draw_facing_marker, credits_draw_lines, ui_msgbox.
pf_video_draw_line:
    enter 0xc, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov dx, 0x3ce
    mov ah, byte ptr [g_vga_state]
    mov al, 3
    out dx, ax
    mov esi, dword ptr [s_vga_row_bytes]
    org 044fh
    jmp dword ptr [ebp - 0xc]
    xchg ebx, ebx
L_00039d84:
    mov eax, dword ptr [ebp + 8]
    mov ebx, dword ptr [ebp + 0x10]
    db 08bh, 0cbh    ; mov ecx, ebx (WASM encodes it differently)
    db 02bh, 0c8h    ; sub ecx, eax (WASM encodes it differently)
    jge short L_00039d94
    neg ecx
    db 08bh, 0c3h    ; mov eax, ebx (WASM encodes it differently)
L_00039d94:
    inc ecx
    push ecx
    db 08bh, 0d0h    ; mov edx, eax (WASM encodes it differently)
    mov ecx, dword ptr [ebp + 0xc]
    call L_0003ab38
    mov ah, 1
    shl ah, cl
    mov al, 2
    mov dx, 0x3c4
    out dx, ax
    pop ecx
    mov eax, dword ptr [ebp + 0x18]
L_00039db0:
    mov ah, byte ptr [ebx]
    mov byte ptr [ebx], al
    db 003h, 0deh    ; add ebx, esi (WASM encodes it differently)
    dec ecx
    jne short L_00039db0
    jmp near ptr L_00039e99
    xchg ebx, ebx
L_00039dc0:
    cld
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov dh, 0xf
    shl dh, cl
    mov ecx, dword ptr [ebp + 0x14]
    and cl, 3
    xor cl, 3
    mov dl, 0xf0
    sar dl, cl
    not dl
    mov eax, dword ptr [ebp + 0x14]
    mov ebx, dword ptr [ebp + 0xc]
    mov cl, 2
    shr eax, cl
    shr ebx, cl
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    db 02bh, 0cbh    ; sub ecx, ebx (WASM encodes it differently)
    db 08bh, 0dah    ; mov ebx, edx (WASM encodes it differently)
    mov eax, dword ptr [ebp + 0x18]
    xchg esi, eax
    mov al, 2
    mov dx, 0x3c4
    db 00ah, 0ffh    ; or bh, bh (WASM encodes it differently)
    js short L_00039e14
    db 00bh, 0c9h    ; or ecx, ecx (WASM encodes it differently)
    jne short L_00039e09
    db 022h, 0dfh    ; and bl, bh (WASM encodes it differently)
    jmp short L_00039e21
L_00039e09:
    db 08ah, 0e7h    ; mov ah, bh (WASM encodes it differently)
    out dx, ax
    xchg esi, eax
    mov ah, byte ptr [edi]
    stosb
    dec ecx
    je short L_00039e20
L_00039e14:
    xchg esi, eax
    mov ah, 0xff
    out dx, ax
    xchg esi, eax
L_00039e1a:
    mov ah, byte ptr [edi]
    stosb
    dec ecx
    jne short L_00039e1a
L_00039e20:
    xchg esi, eax
L_00039e21:
    db 08ah, 0e3h    ; mov ah, bl (WASM encodes it differently)
    out dx, ax
    xchg esi, eax
    mov ah, byte ptr [edi]
    stosb
    jmp short L_00039e99
    nop
L_00039e2c:
    mov eax, dword ptr [ebp + 0x18]
L_00039e2f:
    mov ah, byte ptr [edi]
    mov byte ptr [edi], al
    xchg dword ptr [s_vga_scratch], eax
    shl ah, 1
    and ah, 0xf
    db 00ah, 0e4h    ; or ah, ah (WASM encodes it differently)
    jne short L_00039e45
    mov ah, 1
    inc edi
L_00039e45:
    out dx, ax
    xchg dword ptr [s_vga_scratch], eax
    db 00bh, 0f6h    ; or esi, esi (WASM encodes it differently)
    jns short L_00039e59
    add esi, dword ptr [ebp - 4]
    dec ecx
    jne short L_00039e2f
    jmp short L_00039e99
L_00039e59:
    add esi, dword ptr [ebp - 8]
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    dec ecx
    jne short L_00039e2f
    jmp short L_00039e99
    nop
L_00039e64:
    mov eax, dword ptr [ebp + 0x18]
L_00039e67:
    mov ah, byte ptr [edi]
    mov byte ptr [edi], al
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    db 00bh, 0f6h    ; or esi, esi (WASM encodes it differently)
    jns short L_00039e79
    add esi, dword ptr [ebp - 4]
    dec ecx
    jne short L_00039e67
    jmp short L_00039e99
L_00039e79:
    xchg dword ptr [s_vga_scratch], eax
    shl ah, 1
    and ah, 0xf
    db 00ah, 0e4h    ; or ah, ah (WASM encodes it differently)
    jne short L_00039e8b
    mov ah, 1
    inc edi
L_00039e8b:
    out dx, ax
    xchg dword ptr [s_vga_scratch], eax
    add esi, dword ptr [ebp - 8]
    dec ecx
    jne short L_00039e67
L_00039e99:
    mov dx, 0x3ce
    mov ax, 3
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_scroll_cols - scrolls the contents of the draw page sideways with latch copies (write mode 1, map mask
; 0xF, rep movsb over a whole page).
; Stack arg: v, pixels to scroll: forward copy for v >= 0, backward (std) for v < 0; v/4 bytes per plane.
; NOTE (original behaviour): the forward branch loads esi = v/4 without adding the page base, so it only works for
; the first page (possible original bug). No caller in the game except the dead wrappers gfx_scroll_cols /
; gfx_scroll_cols_back.
pf_video_scroll_cols:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov ecx, dword ptr [ebp + 8]
    cmp cx, 0
    jl short L_00039ef9
    mov edi, dword ptr [s_vga_draw_base]
    db 08bh, 0f1h    ; mov esi, ecx (WASM encodes it differently)
    shr esi, 2
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    mov ecx, dword ptr [s_vga_page_size_div16]
    shl ecx, 4
    rep movsb
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_00039ef9:
    neg ecx
    mov edi, dword ptr [s_vga_draw_base]
    mov eax, dword ptr [s_vga_page_size_div16]
    shl eax, 4
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    dec edi
    shr ecx, 2
    db 08bh, 0f7h    ; mov esi, edi (WASM encodes it differently)
    db 02bh, 0f1h    ; sub esi, ecx (WASM encodes it differently)
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    std
    rep movsb
    cld
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_scroll_rows - moves whole scanlines of the draw page with latch copies (write mode 1).
; Stack args: rows (number of scanlines moved), offset (row offset; negative = copy backwards from the bottom with
; std). Each scanline is 80 bytes. Used only by the scroll wrappers gfx_scroll_rows_a / gfx_scroll_rows_b, which are
; not called by the game.
pf_video_scroll_rows:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 8]
    cmp dx, 0
    jl short L_00039f98
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
    call L_0003ab38
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    mov edi, dword ptr [s_vga_draw_base]
    mov ebx, dword ptr [s_vga_row_bytes]
    mul ebx
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    cld
    rep movsb
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_00039f98:
    neg edx
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
    call L_0003ab38
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    mov edx, dword ptr [s_vga_rows]
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    dec esi
    dec edi
    mov ebx, dword ptr [s_vga_row_bytes]
    mul ebx
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    std
    rep movsb
    cld
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_set_draw_page - selects the page that all drawing routines write to.
; Stack arg: page (0 or 1). Sets s_vga_draw_page and the draw base address 0xA0000 + page * page size. Callers:
; gfx_set_draw_page, gfx_set_mode.
pf_video_set_draw_page:
    enter 0, 0
    mov eax, dword ptr [ebp + 8]
    call L_0003ab6c
    leave
    ret
    xchg ebx, ebx
; pf_video_show_page - makes a page the visible one.
; Stack arg: page. Loads the CRTC start address (registers 0Ch / 0Dh) with page * page size / 16 * 16 bytes and
; waits for the vertical retrace. Callers: gfx_set_show_page, gfx_set_mode.
pf_video_show_page:
    enter 0, 0
    push edx
    push ebx
    mov eax, dword ptr [ebp + 8]
    mov edx, dword ptr [s_vga_page_size_div16]
    shr edx, 4
    mul edx
    db 08ah, 0f8h    ; mov bh, al (WASM encodes it differently)
    db 032h, 0dbh    ; xor bl, bl (WASM encodes it differently)
    call L_0003abf4
    pop ebx
    pop edx
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_copy_page - copies the whole current draw page onto another page with latch copies (write mode 1: one
; read and one write move four pixels).
; Stack arg: destination page. Used for page flips and to duplicate a finished frame.
pf_video_copy_page:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 8]
    mov edx, dword ptr [s_vga_page_size_div16]
    mul edx
    add eax, 0xa000
    shl eax, 4
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov esi, dword ptr [s_vga_draw_base]
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    mov ecx, dword ptr [s_vga_page_size_div16]
    shl cx, 4
    rep movsb
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_copy_rect - copies a rectangle from the current draw page to another page with latch copies.
; Stack args: destination page, source row, source column, destination row, destination column, rows, columns. The
; destination address is computed by temporarily switching the draw page to the destination and back. Callers:
; gfx_page_copy_region(_with_item), gfx_wipe_random_rows, credits_run.
pf_video_copy_rect:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0003ab38
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    add dword ptr [ebp + 0x20], ecx
    mov eax, dword ptr [ebp + 8]
    mov ah, byte ptr [s_vga_draw_page]
    call L_0003ab6c
    push dword ptr [s_vga_row_bytes]
    mov edx, dword ptr [ebp + 0x14]
    mov ecx, dword ptr [ebp + 0x18]
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    db 08ah, 0c4h    ; mov al, ah (WASM encodes it differently)
    call L_0003ab6c
    mov dx, 0x3ce
    mov ax, 0x4105
    out dx, ax
    mov dx, 0x3c4
    mov ax, 0xf02
    out dx, ax
    mov edx, dword ptr [ebp + 0x20]
    add edx, 3
    shr edx, 2
    mov eax, dword ptr [ebp + 0x1c]
    pop ebx
    db 02bh, 0dah    ; sub ebx, edx (WASM encodes it differently)
    push ebp
    mov ebp, dword ptr [s_vga_row_bytes]
    db 02bh, 0eah    ; sub ebp, edx (WASM encodes it differently)
    cld
L_0003a0e6:
    db 08bh, 0cah    ; mov ecx, edx (WASM encodes it differently)
    rep movsb
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    db 003h, 0f5h    ; add esi, ebp (WASM encodes it differently)
    dec eax
    jne short L_0003a0e6
    pop ebp
    mov dx, 0x3ce
    mov ax, 0x4005
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; pf_video_set_split_row - sets the split-screen (line compare) scanline; 0xFF disables the split.
; Stack arg: row. Calls the CRTC helper below. Callers: gfx_set_mode, ui_msgbox.
pf_video_set_split_row:
    enter 0, 0
    push ecx
    mov ecx, dword ptr [ebp + 8]
    call L_0003ac10
    pop ecx
    leave
    ret
; pf_video_read_rect - reads a rectangle of the draw page into memory, one plane after the other.
; Stack args: buffer, row, column, rows, columns. For each plane 0..3 (graphics controller read map select) every
; row contributes ceil((columns + phase) / 4) bytes, so the buffer is plane-major. Used by gfx_get_block (mouse
; cursor background, sprite grabbing, screen saves).
pf_video_read_rect:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov ebx, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x18]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    mov edi, dword ptr [ebp + 8]
    push ebx
    push esi
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08bh, 0d9h    ; mov ebx, ecx (WASM encodes it differently)
    call L_0003ab38
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    pop ebx
    db 003h, 0d9h    ; add ebx, ecx (WASM encodes it differently)
    db 08bh, 0d3h    ; mov edx, ebx (WASM encodes it differently)
    add edx, 3
    shr edx, 2
    pop ecx
    mov ebx, dword ptr [s_vga_row_bytes]
    db 02bh, 0dah    ; sub ebx, edx (WASM encodes it differently)
    cld
    mov ax, 4
L_0003a152:
    push ecx
    push esi
    push edx
    mov dx, 0x3ce
    out dx, ax
    pop edx
L_0003a15c:
    push ecx
    db 08bh, 0cah    ; mov ecx, edx (WASM encodes it differently)
    rep movsb
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    pop ecx
    dec ecx
    jne short L_0003a15c
    pop esi
    pop ecx
    inc ah
    cmp ah, 4
    jl short L_0003a152
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; pf_video_write_rect - writes a plane-major rectangle back to the draw page: the inverse of pf_video_read_rect,
; with the sequencer map mask rotated per plane.
; Stack args: buffer, row, column, rows, columns. Used by gfx_put_block (cursor background restore, screen restore).
pf_video_write_rect:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov ebx, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x18]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    mov edi, dword ptr [ebp + 8]
    push ebx
    push esi
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08bh, 0d9h    ; mov ebx, ecx (WASM encodes it differently)
    call L_0003ab38
    db 08bh, 0f3h    ; mov esi, ebx (WASM encodes it differently)
    xchg edi, esi
    pop ebx
    db 003h, 0d9h    ; add ebx, ecx (WASM encodes it differently)
    db 08bh, 0d3h    ; mov edx, ebx (WASM encodes it differently)
    add edx, 3
    shr edx, 2
    pop ecx
    mov ebx, dword ptr [s_vga_row_bytes]
    org 0c35h
    pop edi
    pop ecx
    pop edx
    dec edx
    je short L_0003a57c
    rol ah, 1
    adc edi, 0
    push edx
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    pop edx
    jmp short L_0003a541
L_0003a57c:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_blit_remap - draws sprite number n of a picture with every pixel translated through a 256-byte colour
; table; the key colour is skipped.
; Stack args: n, row, column, picture, table. SELF-MODIFYING: the table address is patched into the two "mov
; al,[ebx+imm32]" instructions on entry. Callers: gfx_draw_image_remap, gfx_draw_res_remap (tables for the light
; levels and damage tints).
pf_video_blit_remap:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 0x18]
    mov dword ptr [L_0003a60b], eax
    mov dword ptr [L_0003a672], eax
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    mov ebx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 0x14]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    shl ah, cl
    push eax
    movzx eax, word ptr [esi + 4]
    push eax
    movzx eax, byte ptr [esi + 6]
    push eax
    movzx eax, byte ptr [esi + 7]
    push eax
    movzx eax, word ptr [esi]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    pop ebx
    test bl, 0x80
    jne short L_0003a638
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    shr ebx, 1
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    cld
    mov dx, 0x3c4
    out dx, ax
    mov bh, 4
L_0003a5f7:
    push edi
    push ecx
    push ebx
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
L_0003a5fe:
    db 08ah, 0cbh    ; mov cl, bl (WASM encodes it differently)
    shl cx, 1
    push bx
L_0003a605:
    lodsb
    movzx ebx, al
    db 08ah, 083h
L_0003a60b:
    db 078h, 056h, 034h, 012h
    stosb
    dec ecx
    jne short L_0003a605
    pop bx
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0003a5fe
    pop ebx
    pop ecx
    pop edi
    dec bh
    je short L_0003a630
    rol ah, 1
    adc edi, 0
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    jmp short L_0003a5f7
L_0003a630:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0003a638:
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    mov bh, byte ptr [esi]
    inc esi
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_scratch], ecx
    mov dx, 4
L_0003a65b:
    push dx
    push cx
    push edi
    db 066h, 08bh, 0d1h    ; mov dx, cx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
L_0003a665:
    db 08ah, 0cbh    ; mov cl, bl (WASM encodes it differently)
L_0003a667:
    cmp byte ptr [esi], bh
    je short L_0003a67d
    push ebx
    lodsb
    movzx ebx, al
    db 08ah, 083h
L_0003a672:
    db 078h, 056h, 034h, 012h
    stosb
    pop ebx
    dec ecx
    jne short L_0003a667
    jmp short L_0003a682
L_0003a67d:
    inc edi
    inc esi
    dec ecx
    jne short L_0003a667
L_0003a682:
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec dx
    jne short L_0003a665
    mov ecx, dword ptr [s_vga_scratch]
    pop edi
    pop cx
    pop dx
    dec dx
    je short L_0003a6a8
    rol ah, 1
    adc edi, 0
    push edx
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    pop edx
    jmp short L_0003a65b
L_0003a6a8:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_blit_clip - draws sprite number n clipped by a clip record, plane by plane, skipping the key colour.
; Stack args: n, row, column, clip (six ints computed by gfx_draw_image_clip: bytes to skip at the start and end,
; visible rows, left and right column skips, visible columns), picture. Copies the clip record into the s_clip_*
; variables. SELF-MODIFYING: the key colour is patched into the compare. Caller: gfx_draw_image_clip.
pf_video_blit_clip:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edi, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x18]
    mov dword ptr [s_clip_partial_flag], 0
    mov dword ptr [s_clip_planes_skipped], 0
    mov eax, dword ptr [edi]
    shr eax, 2
    mov dword ptr [s_clip_skip_head], eax
    org 0baah
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    shr ebx, 1
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    cld
    mov dx, 0x3c4
    out dx, ax
    mov bh, 4
L_0003a4eb:
    push edi
    push ecx
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
L_0003a4ef:
    movzx ecx, bl
    shl ecx, 1
L_0003a4f4:
    lodsb
    db 02ch
L_0003a4f6:
    db 000h
    stosb
    dec ecx
    jne short L_0003a4f4
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0003a4ef
    pop ecx
    pop edi
    dec bh
    je short L_0003a515
    rol ah, 1
    adc edi, 0
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    jmp short L_0003a4eb
L_0003a515:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0003a51d:
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    mov bh, byte ptr [esi]
    inc esi
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_scratch], ecx
    mov edx, 4
L_0003a541:
    push edx
    push ecx
    push edi
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
L_0003a546:
    movzx ecx, bl
L_0003a549:
    lodsb
    db 03ah, 0c7h    ; cmp al, bh (WASM encodes it differently)
    je short L_0003a556
    db 02ch
L_0003a54f:
    db 000h
    stosb
    dec ecx
    jne short L_0003a549
    jmp short L_0003a55a
L_0003a556:
    inc edi
    dec ecx
    jne short L_0003a549
L_0003a55a:
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0003a546
    mov ecx, dword ptr [s_vga_scratch]
    org 0b2ah
    pop edi
    pop dx
    dec dx
    je short L_0003a470
    rol ah, 1
    adc edi, 0
    push edx
    mov dx, 0x3c4
    out dx, ax
    pop edx
    jmp short L_0003a435
L_0003a470:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_blit_shaded - like pf_video_blit (key colour skipped) but subtracts a colour offset from every pixel:
; draws the sprite darker or lighter in palette steps.
; Stack args: n, row, column, picture, shade. SELF-MODIFYING: the shade is patched into the immediate of the "sub
; al,imm8" instructions. Callers: gfx_draw_image_mono, gfx_draw_res_mono (light level / sky shade).
pf_video_blit_shaded:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 0x18]
    mov byte ptr [L_0003a4f6], al
    mov byte ptr [L_0003a54f], al
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    mov ebx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 0x14]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    shl ah, cl
    push eax
    movzx eax, word ptr [esi + 4]
    push eax
    movzx eax, byte ptr [esi + 6]
    push eax
    movzx eax, byte ptr [esi + 7]
    push eax
    movzx eax, word ptr [esi]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    pop ebx
    test bl, 0x80
    jne short L_0003a51d
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    org 0881h
    db 02bh, 0dah    ; sub ebx, edx (WASM encodes it differently)
    cld
    mov ax, 0x102
L_0003a1b8:
    push ecx
    push edi
    push edx
    mov dx, 0x3c4
    out dx, ax
    pop edx
L_0003a1c2:
    push ecx
    db 08bh, 0cah    ; mov ecx, edx (WASM encodes it differently)
    rep movsb
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    pop ecx
    dec ecx
    jne short L_0003a1c2
    pop edi
    pop ecx
    shl ah, 1
    cmp ah, 0x10
    jl short L_0003a1b8
    mov dx, 0x3c4
    mov ah, 0xff
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_sprite_data_size - size in bytes of the pixel data of n sprites.
; Stack args: n, w, h, 8 (factor), key. Result in eax: n * w * h * 8, plus n when the key colour is not 0xFF (one
; key byte per sprite). Callers: gfx_grab_sprite, res_sprite_load.
pf_video_sprite_data_size:
    enter 0, 0
    push edx
    mov eax, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 0x10]
    mul edx
    mov edx, dword ptr [ebp + 8]
    mul edx
    shl eax, 3
    cmp dword ptr [ebp + 0x18], 0xff
    je short L_0003a209
    add eax, dword ptr [ebp + 8]
L_0003a209:
    pop edx
    leave
    ret
; pf_video_sprite_store_chunky - stores one sprite from a chunky buffer (one byte per pixel) into a sprite record in
; plane-major layout.
; Stack args: index, key flag/colour, pixels, picture, count. Writes the key colour first when given, then
; distributes every group of four source pixels over the four planes (movsb x4 with the destination advancing by
; count/4 - 1 per plane). Callers: lzss_put_byte (picture row buffer), res_sprite_load.
pf_video_sprite_store_chunky:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov esi, dword ptr [ebp + 0x10]
    mov edi, dword ptr [ebp + 0x14]
    mov ecx, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 8]
    movzx eax, word ptr [edi]
    mul edx
    add eax, 8
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp + 0x18]
    cmp al, 0xff
    je short L_0003a235
    mov byte ptr [edi], al
    inc edi
L_0003a235:
    shr ecx, 2
    db 08bh, 0c1h    ; mov eax, ecx (WASM encodes it differently)
    dec eax
L_0003a23b:
    db 08bh, 0dfh    ; mov ebx, edi (WASM encodes it differently)
    movsb
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    movsb
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    movsb
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    movsb
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    inc edi
    dec ecx
    jne short L_0003a23b
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; pf_video_sprite_mirror - mirrors sprite number n of a picture left to right in place.
; Stack args: n, picture. Reverses every row inside its plane and swaps plane 0 with plane 3 and plane 1 with plane
; 2 (two loops of xchg with one pointer walking backwards). Callers: gfx_mirror_picture, hud_draw_hand_button,
; inventory_draw_paper_doll.
pf_video_sprite_mirror:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov esi, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 8]
    movzx eax, word ptr [esi]
    mul edx
    add eax, 8
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov ax, word ptr [esi + 4]
    movzx dx, byte ptr [esi + 6]
    shl dl, 1
    mov bl, byte ptr [esi + 7]
    db 08bh, 0f7h    ; mov esi, edi (WASM encodes it differently)
    test bl, 0x80
    je short L_0003a289
    inc esi
L_0003a289:
    push ax
    push dx
    mul dx
    movzx ebx, ax
    pop dx
    pop ax
    push ebx
    push esi
    db 066h, 08bh, 0cbh    ; mov cx, bx (WASM encodes it differently)
    shl bx, 1
    db 066h, 003h, 0d9h    ; add bx, cx (WASM encodes it differently)
    db 066h, 08bh, 0cah    ; mov cx, dx (WASM encodes it differently)
    dec cx
    db 066h, 003h, 0d9h    ; add bx, cx (WASM encodes it differently)
    db 066h, 08bh, 0c8h    ; mov cx, ax (WASM encodes it differently)
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    push ax
L_0003a2b3:
    push cx
    db 066h, 08bh, 0cah    ; mov cx, dx (WASM encodes it differently)
L_0003a2b8:
    mov al, byte ptr [esi]
    xchg byte ptr [edi], al
    mov byte ptr [esi], al
    dec edi
    inc esi
    dec cx
    jne short L_0003a2b8
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    pop cx
    dec cx
    jne short L_0003a2b3
    pop ax
    pop esi
    pop ebx
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    db 066h, 08bh, 0cah    ; mov cx, dx (WASM encodes it differently)
    dec cx
    db 066h, 003h, 0d9h    ; add bx, cx (WASM encodes it differently)
    db 066h, 08bh, 0c8h    ; mov cx, ax (WASM encodes it differently)
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
L_0003a2e3:
    push cx
    db 066h, 08bh, 0cah    ; mov cx, dx (WASM encodes it differently)
L_0003a2e8:
    mov al, byte ptr [esi]
    xchg byte ptr [edi], al
    mov byte ptr [esi], al
    dec edi
    inc esi
    dec cx
    jne short L_0003a2e8
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
    pop cx
    dec cx
    jne short L_0003a2e3
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    nop
; pf_video_sprite_flip - flips sprite number n of a picture top to bottom in place.
; Stack args: n, picture. Per plane, swaps row i with row height-1-i (xchg with one pointer walking backwards by two
; rows per step). Caller: gfx_flip_picture.
pf_video_sprite_flip:
    enter 0x10, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov esi, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 8]
    movzx eax, word ptr [esi]
    mul edx
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    add edi, 8
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    movzx eax, word ptr [esi + 4]
    mov dword ptr [ebp - 4], eax
    movzx edx, byte ptr [esi + 6]
    mov dword ptr [ebp - 8], edx
    mov bl, byte ptr [esi + 7]
    db 08bh, 0f7h    ; mov esi, edi (WASM encodes it differently)
    mov dword ptr [ebp - 0x10], 4
    test bl, 0x80
    je short L_0003a343
    inc esi
L_0003a343:
    dec eax
    mul edx
    shl eax, 1
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov edx, dword ptr [ebp - 8]
    shl edx, 1
L_0003a34f:
    push esi
    mov ecx, dword ptr [ebp - 4]
    shr ecx, 1
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0fbh    ; add edi, ebx (WASM encodes it differently)
L_0003a359:
    push ecx
    db 08bh, 0cah    ; mov ecx, edx (WASM encodes it differently)
L_0003a35c:
    mov al, byte ptr [esi]
    xchg byte ptr [edi], al
    mov byte ptr [esi], al
    inc edi
    inc esi
    dec ecx
    jne short L_0003a35c
    pop ecx
    db 02bh, 0fah    ; sub edi, edx (WASM encodes it differently)
    db 02bh, 0fah    ; sub edi, edx (WASM encodes it differently)
    dec ecx
    jne short L_0003a359
    pop esi
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    db 003h, 0f2h    ; add esi, edx (WASM encodes it differently)
    dec dword ptr [ebp - 0x10]
    jne short L_0003a34f
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
; pf_video_blit - draws sprite number n of a picture to the draw page.
; Stack args: n, row, column, picture (header: word +0 bytes per sprite, +4 rows, byte +6 width in 8-pixel units,
; byte +7 flags, bit 7 = sprite has a key colour byte, data from +8). Four plane passes (map mask 0x11 rotated) with
; rep movsw / movsb, or byte by byte skipping the key colour when flag bit 0x80 is set. Callers: gfx_draw_image,
; gfx_draw_res, gfx_draw_image_clip, title and manual screens.
pf_video_blit:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov edx, dword ptr [ebp + 8]
    mov ecx, dword ptr [ebp + 0xc]
    mov ebx, dword ptr [ebp + 0x10]
    mov esi, dword ptr [ebp + 0x14]
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    shl ah, cl
    push eax
    movzx eax, word ptr [esi + 4]
    push eax
    movzx eax, byte ptr [esi + 6]
    push eax
    movzx eax, byte ptr [esi + 7]
    push eax
    movzx eax, word ptr [esi]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    pop ebx
    test bl, 0x80
    jne short L_0003a411
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    shr ebx, 1
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    cld
    mov dx, 0x3c4
    out dx, ax
    mov bh, 4
L_0003a3e6:
    push edi
    push ecx
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
L_0003a3ec:
    db 08ah, 0cbh    ; mov cl, bl (WASM encodes it differently)
    rep movsw
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0003a3ec
    pop ecx
    pop edi
    dec bh
    je short L_0003a409
    rol ah, 1
    adc edi, 0
    mov dx, 0x3c4
    out dx, ax
    jmp short L_0003a3e6
L_0003a409:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0003a411:
    pop ebx
    pop ecx
    shl ebx, 1
    mov edx, dword ptr [s_vga_row_bytes]
    db 02bh, 0d3h    ; sub edx, ebx (WASM encodes it differently)
    pop eax
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    cld
    mov bh, byte ptr [esi]
    inc esi
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_scratch], ecx
    mov dx, 4
L_0003a435:
    push dx
    push edi
    db 066h, 08bh, 0d1h    ; mov dx, cx (WASM encodes it differently)
    db 033h, 0c9h    ; xor ecx, ecx (WASM encodes it differently)
L_0003a43d:
    db 08ah, 0cbh    ; mov cl, bl (WASM encodes it differently)
L_0003a43f:
    cmp byte ptr [esi], bh
    je short L_0003a449
    movsb
    dec ecx
    jne short L_0003a43f
    jmp short L_0003a44e
L_0003a449:
    inc edi
    inc esi
    dec ecx
    jne short L_0003a43f
L_0003a44e:
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec dx
    jne short L_0003a43d
    mov ecx, dword ptr [s_vga_scratch]
    org 01072h
    mov dword ptr [s_clip_plane_count], 4
    pop ebx
    shr ebx, 2
    pop eax
    mov edx, dword ptr [s_clip_planes_skipped]
    cmp edx, 0
    je short L_0003a9c7
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    dec edx
    dec dword ptr [s_clip_plane_count]
    rol ah, 1
L_0003a9c7:
    mov ecx, dword ptr [s_clip_rows]
    mov edx, dword ptr [s_vga_row_bytes]
    sub edx, dword ptr [s_clip_cols]
    sub edx, dword ptr [s_clip_right_bytes]
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_scratch], ecx
    mov edx, dword ptr [s_clip_plane_count]
L_0003a9f4:
    push edi
    push edx
    db 066h, 08bh, 0d1h    ; mov dx, cx (WASM encodes it differently)
    add esi, dword ptr [s_clip_skip_head]
L_0003a9ff:
    mov ecx, dword ptr [s_clip_cols]
    add esi, dword ptr [s_clip_left_bytes]
L_0003aa0b:
    db 080h, 03eh
L_0003aa0d:
    db 004h
    je short L_0003aa19
    lodsb
    db 02ch
L_0003aa12:
    db 003h
    stosb
    dec ecx
    jne short L_0003aa0b
    jmp short L_0003aa1e
L_0003aa19:
    inc edi
    inc esi
    dec ecx
    jne short L_0003aa0b
L_0003aa1e:
    mov ecx, dword ptr [s_clip_right_bytes]
    db 003h, 0f9h    ; add edi, ecx (WASM encodes it differently)
    db 003h, 0f1h    ; add esi, ecx (WASM encodes it differently)
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0003a9ff
    mov ecx, dword ptr [s_vga_scratch]
    pop edx
    pop edi
    add esi, dword ptr [s_clip_skip_tail]
    dec edx
    je short L_0003aa93
    rol ah, 1
    jae short L_0003aa84
    inc edi
    cmp dword ptr [s_clip_left_bytes], 0
    je short L_0003aa6d
    dec dword ptr [s_clip_left_bytes]
    dec ebp
    dec edi
    cmp dword ptr [s_clip_partial_flag], 0
    je short L_0003aa65
    inc dword ptr [s_clip_right_bytes]
    jmp short L_0003aa84
L_0003aa65:
    inc dword ptr [s_clip_cols]
    jmp short L_0003aa84
L_0003aa6d:
    cmp dword ptr [s_clip_partial_flag], 0
    je short L_0003aa84
    inc dword ptr [s_clip_right_bytes]
    dec dword ptr [s_clip_cols]
    org 0f95h
    mov edi, dword ptr [ebp + 0x14]
    mov esi, dword ptr [ebp + 0x18]
    mov eax, dword ptr [edi]
    shr eax, 2
    mov dword ptr [s_clip_skip_head], eax
    mov eax, dword ptr [edi + 4]
    shr eax, 2
    mov dword ptr [s_clip_skip_tail], eax
    mov eax, dword ptr [edi + 8]
    mov dword ptr [s_clip_rows], eax
    mov eax, dword ptr [edi + 0xc]
    add eax, 3
    shr eax, 2
    mov dword ptr [s_clip_left_bytes], eax
    mov eax, dword ptr [edi + 0x10]
    and eax, 3
    mov dword ptr [s_clip_phase], eax
    mov eax, dword ptr [edi + 0x10]
    cmp eax, 0
    je short L_0003a916
    mov dword ptr [s_clip_partial_flag], 1
    shr eax, 2
L_0003a916:
    mov dword ptr [s_clip_right_bytes], eax
    mov eax, dword ptr [edi + 0x14]
    add eax, dword ptr [s_clip_phase]
    shr eax, 2
    jne short L_0003a94f
    mov eax, 1
    cmp dword ptr [s_clip_partial_flag], 1
    je short L_0003a94f
    mov eax, 4
    sub eax, dword ptr [edi + 0x14]
    mov dword ptr [s_clip_planes_skipped], eax
    dec dword ptr [s_clip_left_bytes]
    mov eax, 1
L_0003a94f:
    mov dword ptr [s_clip_cols], eax
    mov eax, dword ptr [edi + 0xc]
    and eax, 3
    mov dword ptr [s_clip_phase], eax
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    add ecx, 4
    sub ecx, dword ptr [s_clip_phase]
    and ecx, 3
    shl ah, cl
    push eax
    movzx eax, word ptr [esi]
    push eax
    mov cl, byte ptr [esi + 7]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    mov dh, 0xff
    test cl, 0x80
    jne short L_0003a999
    jmp short L_0003a99c
L_0003a999:
    mov dh, byte ptr [esi]
    inc esi
L_0003a99c:
    mov byte ptr [L_0003aa0d], dh
    org 0f58h
    je short L_0003a897
L_0003a88a:
    push edx
    mov dx, 0x3c4
    out dx, ax
    pop edx
    jmp near ptr L_0003a7fe
L_0003a897:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; pf_video_blit_shaded_clip - clipped variant of pf_video_blit_shaded: clip record (see pf_video_blit_clip) plus a
; colour offset subtracted from every pixel.
; Stack args: n, row, column, clip, picture, shade. SELF-MODIFYING: the shade is patched into the "sub al,imm8"
; instructions. Caller: gfx_draw_image_mono_clip.
pf_video_blit_shaded_clip:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov eax, dword ptr [ebp + 0x1c]
    mov byte ptr [L_0003aa12], al
    org 0e54h
    and ecx, 3
    rol ah, cl
    push eax
    movzx eax, word ptr [esi]
    push eax
    mov cl, byte ptr [esi + 7]
    mul edx
    add eax, 8
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    mov dh, 0xff
    test cl, 0x80
    jne short L_0003a7a1
    jmp short L_0003a7a4
L_0003a7a1:
    mov dh, byte ptr [esi]
    inc esi
L_0003a7a4:
    mov byte ptr [L_0003a816], dh
    org 0f81h
    mov dword ptr [s_clip_partial_flag], 0
    mov dword ptr [s_clip_planes_skipped], 0
    org 0e7ah
    mov dword ptr [s_clip_plane_count], 4
    pop ebx
    shr ebx, 2
    pop eax
    mov edx, dword ptr [s_clip_planes_skipped]
L_0003a7bf:
    cmp edx, 0
    je short L_0003a7d1
    db 003h, 0f3h    ; add esi, ebx (WASM encodes it differently)
    dec edx
    dec dword ptr [s_clip_plane_count]
    rol ah, 1
    jmp short L_0003a7bf
L_0003a7d1:
    mov ecx, dword ptr [s_clip_rows]
    mov edx, dword ptr [s_vga_row_bytes]
    sub edx, dword ptr [s_clip_cols]
    sub edx, dword ptr [s_clip_right_bytes]
    push ebp
    db 08bh, 0eah    ; mov ebp, edx (WASM encodes it differently)
    mov dx, 0x3c4
    out dx, ax
    mov dword ptr [s_vga_scratch], ecx
    mov edx, dword ptr [s_clip_plane_count]
L_0003a7fe:
    push edi
    push edx
    db 08bh, 0d1h    ; mov edx, ecx (WASM encodes it differently)
    add esi, dword ptr [s_clip_skip_head]
L_0003a808:
    mov ecx, dword ptr [s_clip_cols]
    add esi, dword ptr [s_clip_left_bytes]
L_0003a814:
    db 080h, 03eh
L_0003a816:
    db 004h
    je short L_0003a81f
    movsb
    dec ecx
    jne short L_0003a814
    jmp short L_0003a824
L_0003a81f:
    inc edi
    inc esi
    dec ecx
    jne short L_0003a814
L_0003a824:
    mov ecx, dword ptr [s_clip_right_bytes]
    db 003h, 0f9h    ; add edi, ecx (WASM encodes it differently)
    db 003h, 0f1h    ; add esi, ecx (WASM encodes it differently)
    db 003h, 0fdh    ; add edi, ebp (WASM encodes it differently)
    dec edx
    jne short L_0003a808
    mov ecx, dword ptr [s_vga_scratch]
    pop edx
    pop edi
    add esi, dword ptr [s_clip_skip_tail]
    dec edx
    je short L_0003a897
    rol ah, 1
    jae short L_0003a88a
    inc edi
    cmp dword ptr [s_clip_left_bytes], 0
    je short L_0003a873
    dec dword ptr [s_clip_left_bytes]
    dec ebp
    dec edi
    cmp dword ptr [s_clip_partial_flag], 0
    je short L_0003a86b
    inc dword ptr [s_clip_right_bytes]
    jmp short L_0003a88a
L_0003a86b:
    inc dword ptr [s_clip_cols]
    jmp short L_0003a88a
L_0003a873:
    cmp dword ptr [s_clip_partial_flag], 0
    je short L_0003a88a
    inc dword ptr [s_clip_right_bytes]
    dec dword ptr [s_clip_cols]
    org 0dadh
    mov eax, dword ptr [edi + 4]
    shr eax, 2
    mov dword ptr [s_clip_skip_tail], eax
    mov eax, dword ptr [edi + 8]
    mov dword ptr [s_clip_rows], eax
    mov eax, dword ptr [edi + 0xc]
    add eax, 3
    shr eax, 2
    mov dword ptr [s_clip_left_bytes], eax
    mov eax, dword ptr [edi + 0x10]
    and eax, 3
    mov dword ptr [s_clip_phase], eax
    mov eax, dword ptr [edi + 0x10]
    cmp eax, 0
    je short L_0003a71e
    mov dword ptr [s_clip_partial_flag], 1
    shr eax, 2
L_0003a71e:
    mov dword ptr [s_clip_right_bytes], eax
    mov eax, dword ptr [edi + 0x14]
    add eax, dword ptr [s_clip_phase]
    shr eax, 2
    jne short L_0003a757
    mov eax, 1
    cmp dword ptr [s_clip_partial_flag], 1
    je short L_0003a757
    mov eax, 4
    sub eax, dword ptr [edi + 0x14]
    mov dword ptr [s_clip_planes_skipped], eax
    dec dword ptr [s_clip_left_bytes]
    mov eax, 1
L_0003a757:
    mov dword ptr [s_clip_cols], eax
    mov eax, dword ptr [edi + 0xc]
    and eax, 3
    mov dword ptr [s_clip_phase], eax
    mov edx, dword ptr [ebp + 0xc]
    mov ecx, dword ptr [ebp + 0x10]
    call L_0003ab38
    db 08bh, 0fbh    ; mov edi, ebx (WASM encodes it differently)
    mov edx, dword ptr [ebp + 8]
    mov al, 2
    mov ah, 0x11
    add ecx, 4
    sub ecx, dword ptr [s_clip_phase]
    org 01152h
    je short L_0003aa93
L_0003aa84:
    push edx
    mov dx, 0x3c4
    mov al, 2
    out dx, ax
    pop edx
    jmp near ptr L_0003a9f4
L_0003aa93:
    pop ebp
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    nop
; pf_video_sprite_remap - recolours sprite number n of a picture in place through a 256-byte table (xlatb), leaving the
; key colour untouched when the picture has one (flag 0x80).
; Stack args: n, table, picture. Callers: gfx_remap_picture, front_recolour_cursor, spellbook_draw_list,
; spellbook_leave_palette.
pf_video_sprite_remap:
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov esi, dword ptr [ebp + 0x10]
    mov ebx, dword ptr [ebp + 0xc]
    mov edx, dword ptr [ebp + 8]
    movzx eax, word ptr [esi]
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mul edx
    add eax, 8
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov al, byte ptr [esi + 7]
    test al, 0x80
    je short L_0003aada
    mov ah, byte ptr [edi]
    inc edi
L_0003aac6:
    mov al, byte ptr [edi]
    db 03ah, 0c4h    ; cmp al, ah (WASM encodes it differently)
    je short L_0003aacf
    db 0d7h    ; xlatb  (not transcribed)
    mov byte ptr [edi], al
L_0003aacf:
    inc edi
    dec ecx
    jne short L_0003aac6
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0003aada:
    mov al, byte ptr [edi]
    db 0d7h    ; xlatb  (not transcribed)
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne short L_0003aada
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
    enter 0, 0
    push esi
    push edi
    push edx
    push ecx
    push ebx
    mov ebx, dword ptr [ebp + 0xc]
    movzx eax, word ptr [esi]
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    mul edx
    add eax, 8
    db 08bh, 0feh    ; mov edi, esi (WASM encodes it differently)
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov al, byte ptr [esi + 7]
    test al, 0x80
    je short L_0003ab25
    mov ah, byte ptr [edi]
    inc edi
L_0003ab10:
    mov al, byte ptr [edi]
    db 03ah, 0c4h    ; cmp al, ah (WASM encodes it differently)
    je short L_0003ab1a
    db 02ah, 0c3h    ; sub al, bl (WASM encodes it differently)
    mov byte ptr [edi], al
L_0003ab1a:
    inc edi
    dec ecx
    jne short L_0003ab10
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
L_0003ab25:
    mov al, byte ptr [edi]
    db 02ah, 0c3h    ; sub al, bl (WASM encodes it differently)
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne short L_0003ab25
    pop ebx
    pop ecx
    pop edx
    pop edi
    pop esi
    leave
    ret
    xchg ebx, ebx
; Local helper (register call): pixel address of (row, column). In: edx = row, ecx = column. Out: ebx = draw base +
; row * 80 + column / 4 (rows shifted by the two shift counts s_vga_row_shift_a/b, 4 and 2, so that the same code
; serves both page layouts), ecx = column & 3 = the plane of the pixel. Preserves everything else.
L_0003ab38:
    push esi
    push eax
    mov ebx, 0
    db 08bh, 0c2h    ; mov eax, edx (WASM encodes it differently)
    db 08bh, 0f1h    ; mov esi, ecx (WASM encodes it differently)
    mov ecx, dword ptr [s_vga_row_shift_a]
    shl eax, cl
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov ecx, dword ptr [s_vga_row_shift_b]
    shl eax, cl
    db 003h, 0d8h    ; add ebx, eax (WASM encodes it differently)
    db 08bh, 0c6h    ; mov eax, esi (WASM encodes it differently)
    shr eax, 2
    db 003h, 0d8h    ; add ebx, eax (WASM encodes it differently)
    db 08bh, 0ceh    ; mov ecx, esi (WASM encodes it differently)
    and ecx, 3
    add ebx, dword ptr [s_vga_draw_base]
    pop eax
    pop esi
    ret
; Local helper (register call): sets the draw page. In: eax = page (low byte). Stores it in s_vga_draw_page and
; computes s_vga_draw_base = 0xA0000 + page * page size.
L_0003ab6c:
    push eax
    push edx
    and eax, 0xff
    mov dword ptr [s_vga_draw_page], eax
    mov eax, dword ptr [s_vga_draw_page]
    mov edx, dword ptr [s_vga_page_size_div16]
    mul edx
    add eax, 0xa000
    shl eax, 4
    mov dword ptr [s_vga_draw_base], eax
    pop edx
    pop eax
    ret
    xchg ebx, ebx
    nop
; Local helper: clears the whole video memory (0x10000 dwords at 0xA0000, all planes) unless s_vga_keep_screen is
; set. Registers preserved.
L_0003ab98:
    cmp dword ptr [s_vga_keep_screen], 0
    jne short L_0003abc3
    push edi
    push ecx
    push edx
    mov dx, 0x3c4
    mov ah, 0xf
    mov al, 2
    out dx, ax
    mov edi, 0xa0000
    mov eax, 0
    mov ecx, 0x4000
    cld
    rep stosd
    pop edx
    pop ecx
    pop edi
L_0003abc3:
    ret
; Local helper: waits for the next vertical retrace: first until any running retrace ends, then until the next one
; starts (port 3DAh bit 3). A second, unlabelled copy that waits for the end of the retrace follows directly after
; the ret; nothing calls it. Registers preserved.
L_0003abc4:
    push dx
    push ax
    mov dx, 0x3da
L_0003abcc:
    in al, dx
    test al, 8
    jne short L_0003abcc
L_0003abd1:
    in al, dx
    test al, 8
    je short L_0003abd1
    pop ax
    pop dx
    ret
    nop
    push dx
    push ax
    mov dx, 0x3da
L_0003abe4:
    in al, dx
    test al, 8
    je short L_0003abe4
L_0003abe9:
    in al, dx
    test al, 8
    jne short L_0003abe9
    pop ax
    pop dx
    ret
    nop
; Local helper (register call): sets the CRTC start address. In: bh:bl = new start address (high:low, registers 0Ch
; / 0Dh); interrupts are disabled around the register writes, then waits for the retrace.
L_0003abf4:
    push edx
    push ebx
    cli
    mov dx, 0x3d4
    db 08ah, 0e7h    ; mov ah, bh (WASM encodes it differently)
    mov al, 0xc
    out dx, ax
    db 08ah, 0e3h    ; mov ah, bl (WASM encodes it differently)
    inc al
    out dx, ax
    sti
    call L_0003abc4
    pop ebx
    pop edx
    ret
; Local helper (register call): sets the split-screen row. In: ecx = row (0xFF = off). Stores it in s_vga_split_row,
; waits for the retrace and programs the line compare register (CRTC 18h) with its overflow bits in CRTC 7 (bit 4)
; and CRTC 9 (bit 6).
L_0003ac10:
    push edx
    push ecx
    push ebx
    mov dword ptr [s_vga_split_row], ecx
    call L_0003abc4
    mov dx, 0x3d4
    db 066h, 08bh, 0c1h    ; mov ax, cx (WASM encodes it differently)
    shl ax, 1
    db 08ah, 0fch    ; mov bh, ah (WASM encodes it differently)
    db 08ah, 0dfh    ; mov bl, bh (WASM encodes it differently)
    and bx, 0x201
    mov cl, 4
    shl bx, cl
    shl bh, 1
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    mov al, 0x18
    out dx, ax
    mov al, 7
    out dx, al
    inc dx
    in al, dx
    dec dx
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    and ah, 0xef
    db 00ah, 0e3h    ; or ah, bl (WASM encodes it differently)
    mov al, 7
    out dx, ax
    mov al, 9
    out dx, al
    inc dx
    in al, dx
    dec dx
    db 08ah, 0e0h    ; mov ah, al (WASM encodes it differently)
    and ah, 0xbf
    db 00ah, 0e7h    ; or ah, bh (WASM encodes it differently)
    mov al, 9
    out dx, ax
    pop ebx
    pop ecx
    pop edx
    ret
_TEXT ends
end
