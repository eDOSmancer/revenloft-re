; @fragment CODE1:a1db80:1
; a1db80.asm - CODE.1 assembler module (twin of CODE.2 a476f0.asm): the LZSS unpacker and the sprite strip merger of
; the resource loader (600 bytes of code).
; Entry points: lzss_unpack (called from lzss_unpack_start), res_sprite_merge_strips (called from res_sprite_load).
; The 4 KB ring buffer s_lzss_ring is also used as scratch table by res_sprite_merge_strips.
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
extrn stream_get_byte:near
extrn lzss_put_byte:near
extrn g_lzss_done:byte
_DATA segment dword public use32 'DATA'
s_pad_000330e0 label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 000330e0  ........
s_lzss_ring label byte
    db 8212 dup(0)    ; 000330e8
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public lzss_unpack
public res_sprite_merge_strips
; lzss_unpack - streaming LZSS decoder for the packed resource files.
; Classic Okumura LZSS: a 4096-byte ring buffer (s_lzss_ring) pre-filled with 0xFE, write position starting at
; 0xFEE; a flag byte (kept in si, refilled with 0xFF in the high byte as an eight-items-left marker) is consumed LSB
; first; flag bit 1 = literal byte, bit 0 = match coded as two bytes: b1 + the high nibble of b2 form a 12-bit ring
; position, the low nibble of b2 + 3 is the match length (3..18).
; Input bytes come from stream_get_byte(), every output byte goes to lzss_put_byte(c) and is also stored in the
; ring. Decoding ends when g_lzss_done becomes 1 (checked before every input byte).
; No args, no result; uses its own frame for the ring position and the match state. Caller: lzss_unpack_start.
lzss_unpack:
    enter 6, 0
    pushad
    cld
    mov ebx, 0
    mov edi, offset s_lzss_ring
    mov al, 0xfe
    mov ecx, 0xfee
    rep stosb
    mov ax, 0xfee
    mov word ptr [ebp - 6], ax
    db 066h, 033h, 0f6h    ; xor si, si (WASM encodes it differently)
L_0001dba4:
    shr si, 1
    test si, 0x100
    jne short L_0001dbc6
    cmp byte ptr [g_lzss_done], 1
    jne short L_0001dbbc
    jmp near ptr L_0001dc8a
L_0001dbbc:
    call stream_get_byte
    mov ah, 0xff
    db 066h, 08bh, 0f0h    ; mov si, ax (WASM encodes it differently)
L_0001dbc6:
    test si, 1
    je short L_0001dc05
    cmp byte ptr [g_lzss_done], 1
    jne short L_0001dbdb
    jmp near ptr L_0001dc8a
L_0001dbdb:
    call stream_get_byte
    db 032h, 0e4h    ; xor ah, ah (WASM encodes it differently)
    push ax
    call lzss_put_byte
    pop ax
    mov bx, word ptr [ebp - 6]
    mov byte ptr [ebx + s_lzss_ring], al
    inc bx
    and bx, 0xfff
    mov word ptr [ebp - 6], bx
    jmp near ptr L_0001dc85
L_0001dc05:
    cmp byte ptr [g_lzss_done], 1
    je short L_0001dc8a
    call stream_get_byte
    mov word ptr [ebp - 2], ax
    cmp byte ptr [g_lzss_done], 1
    je short L_0001dc8a
    call stream_get_byte
    db 066h, 08bh, 0f8h    ; mov di, ax (WASM encodes it differently)
    and ax, 0xf0
    shl ax, 4
    or ax, word ptr [ebp - 2]
    mov word ptr [ebp - 2], ax
    and di, 0xf
    add di, 2
    db 066h, 033h, 0c9h    ; xor cx, cx (WASM encodes it differently)
    mov word ptr [ebp - 4], cx
L_0001dc47:
    mov bx, word ptr [ebp - 2]
    add bx, word ptr [ebp - 4]
    and bx, 0xfff
    db 066h, 033h, 0c0h    ; xor ax, ax (WASM encodes it differently)
    mov al, byte ptr [ebx + s_lzss_ring]
    push ax
    call lzss_put_byte
    pop ax
    mov bx, word ptr [ebp - 6]
    mov byte ptr [ebx + s_lzss_ring], al
    inc bx
    and bx, 0xfff
    mov word ptr [ebp - 6], bx
    inc word ptr [ebp - 4]
    cmp word ptr [ebp - 4], di
    jle short L_0001dc47
L_0001dc85:
    jmp near ptr L_0001dba4
L_0001dc8a:
    popad
    leave
    ret
    xchg ebx, ebx
    nop
; res_sprite_merge_strips - converts a sprite stored as separate one-row strips into one sprite, in place.
; Arg (stack): pointer to the sprite resource. Header as used here: word +0 data size, +2 strip count n, +4 strip-
; mode flag, byte +6 row width in units of 8 pixels, byte +7 flags (bit 7 adds one byte to the header). Does nothing
; unless the word at +4 is 1.
; It builds a permutation table of 4*n words in the ring buffer area (stride 8 bytes, wrapping by 2), then follows
; the permutation by swapping rows pairwise (repne scasw finds the source slot) and copying each placed row back,
; which reorders the plane-major strip rows. Finally the header is rewritten: word +4 = n, word +2 = 1 (one sprite),
; size = n * width * 8.
; Caller: res_sprite_load (when the strip flag is set).
res_sprite_merge_strips:
    enter 0x24, 0
    pushad
    mov edi, dword ptr [ebp + 8]
    cmp word ptr [edi + 4], 1
    je short L_0001dca4
    jmp near ptr L_0001ddd5
L_0001dca4:
    mov dword ptr [ebp - 0x24], offset s_lzss_ring
    mov dword ptr [ebp - 0x10], edi
    mov dword ptr [ebp - 0x18], edi
    add dword ptr [ebp - 0x10], 8
    add dword ptr [ebp - 0x18], 8
    test byte ptr [edi + 7], 0x80
    je short L_0001dcc5
    inc dword ptr [ebp - 0x10]
    inc dword ptr [ebp - 0x18]
L_0001dcc5:
    movzx eax, word ptr [edi]
    mov dword ptr [ebp - 8], eax
    movzx eax, byte ptr [edi + 6]
    shl eax, 1
    mov dword ptr [ebp - 4], eax
    mov eax, 4
    movzx ebx, word ptr [edi + 2]
    mul ebx
    mov dword ptr [ebp - 0xc], eax
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    shl eax, 1
    db 08bh, 0d0h    ; mov edx, eax (WASM encodes it differently)
    db 033h, 0dbh    ; xor ebx, ebx (WASM encodes it differently)
    db 033h, 0c0h    ; xor eax, eax (WASM encodes it differently)
L_0001dcec:
    mov word ptr [ebx + s_lzss_ring], ax
    add ebx, 8
    inc eax
    db 03bh, 0dah    ; cmp ebx, edx (WASM encodes it differently)
    jb short L_0001dd00
    db 02bh, 0dah    ; sub ebx, edx (WASM encodes it differently)
    add ebx, 2
L_0001dd00:
    dec ecx
    jne short L_0001dcec
    dec dword ptr [ebp - 0xc]
    mov eax, dword ptr [ebp - 4]
    add dword ptr [ebp - 0x10], eax
    mov dword ptr [ebp - 0x1c], 1
L_0001dd13:
    mov edi, dword ptr [ebp - 0x24]
    mov eax, dword ptr [ebp - 0x1c]
    shl eax, 1
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    shr eax, 1
    mov bx, word ptr [edi]
    mov ecx, dword ptr [ebp - 0xc]
    push edi
    cmp ecx, 0
    je short L_0001dd31
    repne scasw
    sub edi, 2
L_0001dd31:
    mov ax, word ptr [edi]
    mov word ptr [edi], bx
    sub edi, offset s_lzss_ring
    shr edi, 1
    mov dword ptr [ebp - 0x20], edi
    pop edi
    mov word ptr [edi], ax
    mov ecx, dword ptr [ebp - 4]
    mov edi, dword ptr [ebp - 0x18]
    mov eax, dword ptr [ebp - 0x1c]
    shr eax, 2
    mov ebx, dword ptr [ebp - 8]
    mul ebx
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp - 0x1c]
    and eax, 3
    mov ebx, dword ptr [ebp - 4]
    mul ebx
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    push edi
    mov esi, dword ptr [ebp - 0x18]
    mov eax, dword ptr [ebp - 0x20]
    shr eax, 2
    mov ebx, dword ptr [ebp - 8]
    mul ebx
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp - 0x20]
    and eax, 3
    mov ebx, dword ptr [ebp - 4]
    mul ebx
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
L_0001dd84:
    mov al, byte ptr [edi]
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
    mov byte ptr [esi], al
    inc edi
    inc esi
    dec ecx
    jne short L_0001dd84
    pop esi
    mov edi, dword ptr [ebp - 0x10]
    mov ecx, dword ptr [ebp - 4]
    rep movsb
    inc dword ptr [ebp - 0x1c]
    mov eax, dword ptr [ebp - 4]
    add dword ptr [ebp - 0x10], eax
    dec dword ptr [ebp - 0xc]
    je short L_0001ddad
    jmp near ptr L_0001dd13
L_0001ddad:
    mov edi, dword ptr [ebp + 8]
    mov ax, word ptr [edi + 2]
    mov word ptr [edi + 4], ax
    mov word ptr [edi + 2], 1
    db 066h, 033h, 0c0h    ; xor ax, ax (WASM encodes it differently)
    db 066h, 033h, 0dbh    ; xor bx, bx (WASM encodes it differently)
    mov ax, word ptr [edi + 4]
    mov bl, byte ptr [edi + 6]
    shl bx, 3
    mul bx
    mov word ptr [edi], ax
L_0001ddd5:
    popad
    leave
    ret
_TEXT ends
end
; @fragment CODE2:a476f0:1
; a476f0.asm - CODE.2 assembler module: the LZSS unpacker and the sprite strip merger of the resource loader (616
; bytes of code).
; Entry points: lzss_unpack (called from lzss_unpack_start), res_sprite_merge_strips (called from res_sprite_load),
; app_exit_hook (empty exit hook called by sys_exit and sys_fatal).
; The 4 KB ring buffer s_lzss_ring (with a 12-byte pad in front) is also used as scratch table by
; res_sprite_merge_strips.
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
extrn stream_get_byte:near
extrn lzss_put_byte:near
extrn g_lzss_done:byte
_DATA segment dword public use32 'DATA'
s_lzss_pad label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 00060604  ............
s_lzss_ring label byte
    db 8212 dup(0)    ; 00060610
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public app_exit_hook
public lzss_unpack
public res_sprite_merge_strips
; app_exit_hook - exit hook that does nothing (a bare ret followed by padding). Called before exit() by sys_exit and
; sys_fatal; the original build probably once linked a cleanup routine here.
app_exit_hook:
    ret
    db 15 dup(0)
; lzss_unpack - streaming LZSS decoder for the packed resource files.
; Classic Okumura LZSS: a 4096-byte ring buffer (s_lzss_ring) pre-filled with 0xFE, write position starting at
; 0xFEE; a flag byte (kept in si, refilled with 0xFF in the high byte as an eight-items-left marker) is consumed LSB
; first; flag bit 1 = literal byte, bit 0 = match coded as two bytes: b1 + the high nibble of b2 form a 12-bit ring
; position, the low nibble of b2 + 3 is the match length (3..18).
; Input bytes come from stream_get_byte(), every output byte goes to lzss_put_byte(c) and is also stored in the
; ring. Decoding ends when g_lzss_done becomes 1 (checked before every input byte).
; No args, no result; uses its own frame for the ring position and the match state. Caller: lzss_unpack_start.
lzss_unpack:
    enter 6, 0
    pushad
    cld
    mov ebx, 0
    mov edi, offset s_lzss_ring
    mov al, 0xfe
    mov ecx, 0xfee
    rep stosb
    mov ax, 0xfee
    mov word ptr [ebp - 6], ax
    db 066h, 033h, 0f6h    ; xor si, si (WASM encodes it differently)
L_00047724:
    shr si, 1
    test si, 0x100
    jne short L_00047746
    cmp byte ptr [g_lzss_done], 1
    jne short L_0004773c
    jmp near ptr L_0004780a
L_0004773c:
    call stream_get_byte
    mov ah, 0xff
    db 066h, 08bh, 0f0h    ; mov si, ax (WASM encodes it differently)
L_00047746:
    test si, 1
    je short L_00047785
    cmp byte ptr [g_lzss_done], 1
    jne short L_0004775b
    jmp near ptr L_0004780a
L_0004775b:
    call stream_get_byte
    db 032h, 0e4h    ; xor ah, ah (WASM encodes it differently)
    push ax
    call lzss_put_byte
    pop ax
    mov bx, word ptr [ebp - 6]
    mov byte ptr [ebx + s_lzss_ring], al
    inc bx
    and bx, 0xfff
    mov word ptr [ebp - 6], bx
    jmp near ptr L_00047805
L_00047785:
    cmp byte ptr [g_lzss_done], 1
    je short L_0004780a
    call stream_get_byte
    mov word ptr [ebp - 2], ax
    cmp byte ptr [g_lzss_done], 1
    je short L_0004780a
    call stream_get_byte
    db 066h, 08bh, 0f8h    ; mov di, ax (WASM encodes it differently)
    and ax, 0xf0
    shl ax, 4
    or ax, word ptr [ebp - 2]
    mov word ptr [ebp - 2], ax
    and di, 0xf
    add di, 2
    db 066h, 033h, 0c9h    ; xor cx, cx (WASM encodes it differently)
    mov word ptr [ebp - 4], cx
L_000477c7:
    mov bx, word ptr [ebp - 2]
    add bx, word ptr [ebp - 4]
    and bx, 0xfff
    db 066h, 033h, 0c0h    ; xor ax, ax (WASM encodes it differently)
    mov al, byte ptr [ebx + s_lzss_ring]
    push ax
    call lzss_put_byte
    pop ax
    mov bx, word ptr [ebp - 6]
    mov byte ptr [ebx + s_lzss_ring], al
    inc bx
    and bx, 0xfff
    mov word ptr [ebp - 6], bx
    inc word ptr [ebp - 4]
    cmp word ptr [ebp - 4], di
    jle short L_000477c7
L_00047805:
    jmp near ptr L_00047724
L_0004780a:
    popad
    leave
    ret
    xchg ebx, ebx
    nop
; res_sprite_merge_strips - converts a sprite stored as separate one-row strips into one sprite, in place.
; Arg (stack): pointer to the sprite resource. Header as used here: word +0 data size, +2 strip count n, +4 strip-
; mode flag, byte +6 row width in units of 8 pixels, byte +7 flags (bit 7 adds one byte to the header). Does nothing
; unless the word at +4 is 1.
; It builds a permutation table of 4*n words in the ring buffer area (stride 8 bytes, wrapping by 2), then follows
; the permutation by swapping rows pairwise (repne scasw finds the source slot) and copying each placed row back,
; which reorders the plane-major strip rows. Finally the header is rewritten: word +4 = n, word +2 = 1 (one sprite),
; size = n * width * 8.
; Caller: res_sprite_load (when the strip flag is set).
res_sprite_merge_strips:
    enter 0x24, 0
    pushad
    mov edi, dword ptr [ebp + 8]
    cmp word ptr [edi + 4], 1
    je short L_00047824
    jmp near ptr L_00047955
L_00047824:
    mov dword ptr [ebp - 0x24], offset s_lzss_ring
    mov dword ptr [ebp - 0x10], edi
    mov dword ptr [ebp - 0x18], edi
    add dword ptr [ebp - 0x10], 8
    add dword ptr [ebp - 0x18], 8
    test byte ptr [edi + 7], 0x80
    je short L_00047845
    inc dword ptr [ebp - 0x10]
    inc dword ptr [ebp - 0x18]
L_00047845:
    movzx eax, word ptr [edi]
    mov dword ptr [ebp - 8], eax
    movzx eax, byte ptr [edi + 6]
    shl eax, 1
    mov dword ptr [ebp - 4], eax
    mov eax, 4
    movzx ebx, word ptr [edi + 2]
    mul ebx
    mov dword ptr [ebp - 0xc], eax
    db 08bh, 0c8h    ; mov ecx, eax (WASM encodes it differently)
    shl eax, 1
    db 08bh, 0d0h    ; mov edx, eax (WASM encodes it differently)
    db 033h, 0dbh    ; xor ebx, ebx (WASM encodes it differently)
    db 033h, 0c0h    ; xor eax, eax (WASM encodes it differently)
L_0004786c:
    mov word ptr [ebx + s_lzss_ring], ax
    add ebx, 8
    inc eax
    db 03bh, 0dah    ; cmp ebx, edx (WASM encodes it differently)
    jb short L_00047880
    db 02bh, 0dah    ; sub ebx, edx (WASM encodes it differently)
    add ebx, 2
L_00047880:
    dec ecx
    jne short L_0004786c
    dec dword ptr [ebp - 0xc]
    mov eax, dword ptr [ebp - 4]
    add dword ptr [ebp - 0x10], eax
    mov dword ptr [ebp - 0x1c], 1
L_00047893:
    mov edi, dword ptr [ebp - 0x24]
    mov eax, dword ptr [ebp - 0x1c]
    shl eax, 1
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    shr eax, 1
    mov bx, word ptr [edi]
    mov ecx, dword ptr [ebp - 0xc]
    push edi
    cmp ecx, 0
    je short L_000478b1
    repne scasw
    sub edi, 2
L_000478b1:
    mov ax, word ptr [edi]
    mov word ptr [edi], bx
    sub edi, offset s_lzss_ring
    shr edi, 1
    mov dword ptr [ebp - 0x20], edi
    pop edi
    mov word ptr [edi], ax
    mov ecx, dword ptr [ebp - 4]
    mov edi, dword ptr [ebp - 0x18]
    mov eax, dword ptr [ebp - 0x1c]
    shr eax, 2
    mov ebx, dword ptr [ebp - 8]
    mul ebx
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp - 0x1c]
    and eax, 3
    mov ebx, dword ptr [ebp - 4]
    mul ebx
    db 003h, 0f8h    ; add edi, eax (WASM encodes it differently)
    push edi
    mov esi, dword ptr [ebp - 0x18]
    mov eax, dword ptr [ebp - 0x20]
    shr eax, 2
    mov ebx, dword ptr [ebp - 8]
    mul ebx
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
    mov eax, dword ptr [ebp - 0x20]
    and eax, 3
    mov ebx, dword ptr [ebp - 4]
    mul ebx
    db 003h, 0f0h    ; add esi, eax (WASM encodes it differently)
L_00047904:
    mov al, byte ptr [edi]
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
    mov byte ptr [esi], al
    inc edi
    inc esi
    dec ecx
    jne short L_00047904
    pop esi
    mov edi, dword ptr [ebp - 0x10]
    mov ecx, dword ptr [ebp - 4]
    rep movsb
    inc dword ptr [ebp - 0x1c]
    mov eax, dword ptr [ebp - 4]
    add dword ptr [ebp - 0x10], eax
    dec dword ptr [ebp - 0xc]
    je short L_0004792d
    jmp near ptr L_00047893
L_0004792d:
    mov edi, dword ptr [ebp + 8]
    mov ax, word ptr [edi + 2]
    mov word ptr [edi + 4], ax
    mov word ptr [edi + 2], 1
    db 066h, 033h, 0c0h    ; xor ax, ax (WASM encodes it differently)
    db 066h, 033h, 0dbh    ; xor bx, bx (WASM encodes it differently)
    mov ax, word ptr [edi + 4]
    mov bl, byte ptr [edi + 6]
    shl bx, 3
    mul bx
    mov word ptr [edi], ax
L_00047955:
    popad
    leave
    ret
_TEXT ends
end
