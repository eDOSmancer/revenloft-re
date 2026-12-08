; @modular CODE2
; vmath.asm - CODE.2: the fixed-point and projection helpers of the 3D view (fixed_mul_trig, fixed_mul_frac,
; view_hit_column_height, view_project_point; their C reference is src/engine/view/vmath.c).  The first part of the
; original module a45680, whose code continues with the AIL run-time (src/thirdparty/ail/ail.asm) and ends with
; math_abs and the scaled sprite drawer (sprscale.asm): the exact build puts the module together from the
; fragments of the three files (lane 5.V, docs/refactor/native-inventory.md section 9 item 5).  The modular build
; links the three objects one behind the other where the module was (link/modular/CODE2/order.txt): this one ends
; at 45870h, the paragraph where the AIL code begins.
.386p
_TEXT segment para public use32 'CODE'
assume cs:_TEXT
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
extrn g_sintab_param7:byte
extrn g_sintab_param3:byte
extrn g_camera:byte
g_view_param_a equ g_camera+000000h        ; state member g_camera.view_param_a (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_x equ g_camera+000008h        ; state member g_camera.ray_x (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_origin_y equ g_camera+00000ch        ; state member g_camera.ray_origin_y (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_y equ g_camera+000010h        ; state member g_camera.ray_y (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_origin_x equ g_camera+000014h        ; state member g_camera.ray_origin_x (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_view_cos equ g_camera+000018h        ; state member g_camera.view_cos (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_view_sin equ g_camera+00001ch        ; state member g_camera.view_sin (include/c2state.h; tools/refactor/statemap.py keeps the offset)
; @fragment CODE2:a45680:4
public fixed_mul_trig
public fixed_mul_frac
public view_hit_column_height
public view_project_point
; @fragment CODE2:a45680:8
; fixed_mul_trig - multiplies a 16.16 value by a sine / cosine table entry. Stack args: a (16.16, signed), b (table
; entry: sign in bit 31, magnitude in the low 16 bits). Result: |a| * (b & 0xFFFF) >> 16 with the sign of a xor the
; sign of b. Callers: view_cast, move_step_vector.
L_00045680:
fixed_mul_trig:
    enter 0, 0
    push bx
    push si
    push di
    mov bx, word ptr [ebp + 0xc]
    mov si, word ptr [ebp + 0xe]
    cmp word ptr [ebp + 0xa], 0
    jge short L_000456a1
    neg dword ptr [ebp + 8]
    xor si, 0x8000
L_000456a1:
    mov ax, word ptr [ebp + 8]
    mul bx
    db 066h, 08bh, 0fah    ; mov di, dx (WASM encodes it differently)
    mov ax, word ptr [ebp + 0xa]
    mul bx
    db 066h, 003h, 0c7h    ; add ax, di (WASM encodes it differently)
    adc dx, 0
    cmp si, 0
    jge short L_000456c9
    neg dx
    neg ax
    sbb dx, 0
L_000456c9:
    shl eax, 0x10
    shrd eax, edx, 0x10
    pop di
    pop si
    pop bx
    leave
    ret
; fixed_mul_frac - multiplies a 16.16 value by an unsigned 16-bit fraction. Stack args: a (sign taken from this one
; only), b (low word is the fraction, the sign of b is ignored). Same code as fixed_mul_trig otherwise. Used by the
; ray stepper in a42620.asm (fraction of the distance to the next grid line times the step per unit).
fixed_mul_frac:
    enter 0, 0
    push bx
    push si
    push di
    mov bx, word ptr [ebp + 0xc]
    mov si, 0
    cmp word ptr [ebp + 0xa], 0
    jge short L_000456f9
    neg dword ptr [ebp + 8]
    xor si, 0x8000
L_000456f9:
    mov ax, word ptr [ebp + 8]
    mul bx
    db 066h, 08bh, 0fah    ; mov di, dx (WASM encodes it differently)
    mov ax, word ptr [ebp + 0xa]
    mul bx
    db 066h, 003h, 0c7h    ; add ax, di (WASM encodes it differently)
    adc dx, 0
    cmp si, 0
    jge short L_00045721
    neg dx
    neg ax
    sbb dx, 0
L_00045721:
    shl eax, 0x10
    shrd eax, edx, 0x10
    pop di
    pop si
    pop bx
    leave
    ret
; view_hit_column_height - projected wall height for the ray hit in the g_ray_* variables: the depth along the
; viewing direction (dx*cos - dy*sin, at least 0x1680) shifted right by 8 divides the projection constant; the
; 16-bit result is the height stored in the column record. Called by the hit recorders of the ray caster
; (a42620.asm).
view_hit_column_height:
    enter 0, 0
    push ecx
    push ebx
    mov eax, dword ptr [g_ray_y]
    sub eax, dword ptr [g_ray_origin_y]
    mov ebx, dword ptr [g_ray_x]
    sub ebx, dword ptr [g_ray_origin_x]
    push dword ptr [g_view_cos]
    push eax
    call L_00045680
    add esp, 8
    push eax
    push dword ptr [g_view_sin]
    push ebx
    call L_00045680
    add esp, 8
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    pop eax
    db 02bh, 0c3h    ; sub eax, ebx (WASM encodes it differently)
    cmp eax, 0x1680
    jge short L_0004577d
    mov eax, 0x1680
L_0004577d:
    shr eax, 8
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    mov eax, dword ptr [g_view_param_a]
    mov edx, 0
    div ebx
    and eax, 0xffff
    pop ebx
    pop ecx
    leave
    ret
    nop
; view_project_point - projects a world point into the view. Stack args: x, y (16.16 world coordinates), pointers
; for the screen column and the apparent size. The point is made relative to the eye (the camera position
; g_ray_origin_*), depth = dx*cos + dy*sin - 0x2000, lateral = dy*cos - dx*sin; column = screen centre + scale *
; lateral / depth, size = projection constant / (depth >> 8). Result: 1 when visible; 0 (and size 0) when the point
; is behind or closer than 0x5800 in depth. Callers: view_collect_monsters, view_collect_fixtures,
; view_collect_missiles, view_collect_floor_items, decal_draw_all.
view_project_point:
    enter 0x10, 0
    pushad
    mov esi, dword ptr [ebp + 0x10]
    mov edi, dword ptr [ebp + 0x14]
    mov eax, dword ptr [ebp + 8]
    sub eax, dword ptr [g_ray_origin_y]
    mov dword ptr [ebp - 0xc], eax
    mov ebx, dword ptr [ebp + 0xc]
    sub ebx, dword ptr [g_ray_origin_x]
    mov dword ptr [ebp - 0x10], ebx
    push dword ptr [g_view_cos]
    push eax
    call L_00045680
    add esp, 8
    push eax
    push dword ptr [g_view_sin]
    push ebx
    call L_00045680
    add esp, 8
    push eax
    pop ebx
    pop eax
    db 02bh, 0c3h    ; sub eax, ebx (WASM encodes it differently)
    sub eax, 0x2000
    mov dword ptr [ebp - 4], eax
    push dword ptr [g_view_sin]
    push dword ptr [ebp - 0xc]
    call L_00045680
    add esp, 8
    push eax
    push dword ptr [g_view_cos]
    push dword ptr [ebp - 0x10]
    call L_00045680
    add esp, 8
    push eax
    pop eax
    pop ebx
    db 003h, 0c3h    ; add eax, ebx (WASM encodes it differently)
    mov dword ptr [ebp - 8], eax
    mov ax, word ptr [ebp - 4]
    mov dx, word ptr [ebp - 2]
    cmp dx, 0
    jl short L_00045828
    jne short L_00045834
    cmp ax, 0x5800
    jae short L_00045834
L_00045828:
    mov word ptr [edi], 0
    mov eax, 0
    jmp short L_00045866
L_00045834:
    mov eax, dword ptr [g_sintab_param7]
    mov ebx, dword ptr [ebp - 8]
    imul ebx
    mov ebx, dword ptr [ebp - 4]
    idiv ebx
    mov dx, word ptr [g_sintab_param3]
    db 066h, 003h, 0d0h    ; add dx, ax (WASM encodes it differently)
    mov word ptr [esi], dx
    mov ebx, dword ptr [ebp - 4]
    sar ebx, 8
    mov eax, dword ptr [g_view_param_a]
    cdq
    idiv ebx
    mov word ptr [edi], ax
    mov eax, 1
L_00045866:
    popad
    leave
    ret
    add byte ptr [eax], al
    add byte ptr [eax], al
    add byte ptr [eax], al
    db 000h
; @modular CODE2
_TEXT ends
end
