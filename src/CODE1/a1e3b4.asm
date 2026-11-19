; @fragment CODE1:a1e3b4:1
; a1e3b4.asm - CODE.1 assembler module: the Miles AIL sound library run-time (2591 bytes of code); twin of the AIL
; part of CODE.2 a45680.asm (CODE.1 loads the LX driver images with the C function lx_load).
; Entry points: ail_* (driver registration and calls, see below).
; The AIL (Audio Interface Library, Miles Design, version 2.x) run-time that the game links for its sound drivers: a
; driver is a 32-bit image (A32*.DLL style, loaded by ail_lx_load in CODE.2) with a table of numbered functions; the
; ail_* entry points below are stubs that put the function number in eax and jump to the dispatcher. The timer
; services (16 user timers plus a system slot driven by one PIT channel 0 interrupt on INT 8) serve the drivers'
; callbacks. Entries without a name belong to AIL calls the game never makes.
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group _DATA
_TEXT segment dword public use32 'CODE'
_TEXT ends
_DATA segment dword public use32 'DATA'
s_ail_timer_count label byte
    db 000h, 000h    ; 0003510c  ..
s_ail_timer_busy label byte
    db 000h, 000h    ; 0003510e  ..
s_ail_timer_callback label byte
    db 64 dup(0)    ; 00035110
s_ail_isr_chain label byte
    db 000h, 000h, 000h, 000h    ; 00035150  ....
s_ail_timer_state label byte
    db 32 dup(0)    ; 00035154
s_ail_timer_hooked label byte
    db 000h, 000h    ; 00035174  ..
s_ail_timer_accum label byte
    db 68 dup(0)    ; 00035176
s_ail_timer_period label byte
    db 68 dup(0)    ; 000351ba
s_ail_timer_quantum label byte
    db 000h, 000h, 000h, 000h    ; 000351fe  ....
s_ail_old_int8_off label byte
    db 000h, 000h, 000h, 000h    ; 00035202  ....
s_ail_old_int8_sel label byte
    db 000h, 000h, 000h, 000h    ; 00035206  ....
s_ail_timer_index label byte
    db 000h, 000h, 000h, 000h    ; 0003520a  ....
s_ail_min_period label byte
    db 000h, 000h, 000h, 000h    ; 0003520e  ....
s_ail_pit_divisor label byte
    db 000h, 000h, 000h, 000h    ; 00035212  ....
s_ail_driver_image label byte
    db 64 dup(0)    ; 00035216
s_ail_driver_timer label byte
    db 64 dup(0)    ; 00035256
s_ail_driver_inited label byte
    db 68 dup(0)    ; 00035296
s_ail_loop_index label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 000352da  ........
s_ail_service_timer label byte
    db 000h, 000h, 000h, 000h    ; 000352e2  ....
s_ail_ds_selector label byte
    db 000h, 000h    ; 000352e6  ..
s_ail_max_drvr_size label byte
    db 0d7h, 000h, 000h, 000h    ; 000352e8  ....
_DATA ends
_TEXT segment dword public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
public ail_startup
public ail_shutdown
public ail_register_driver
public ail_release_driver_handle
public ail_describe_driver
public ail_detect_device
public ail_init_driver
public ail_register_sound_buffer
public ail_format_voc_file
public ail_digital_playback_status
public ail_start_digital_playback
public ail_stop_digital_playback
public ail_state_table_size
public ail_register_sequence
public ail_release_sequence_handle
public ail_default_timbre_cache_size
public ail_define_timbre_cache
public ail_timbre_request
public ail_install_timbre
public ail_start_sequence
public ail_stop_sequence
public ail_resume_sequence
public ail_sequence_status
public ail_sequence_volume
public ail_set_sequence_volume
public ail_set_sequence_tempo
; AIL helper (register call): finds the entry address of a driver function. In: ebx = driver handle (0..15), eax =
; function number. Walks the function table of the driver image (8-byte entries: function number, address; ended by
; -1) and returns the address in eax, or 0 when the handle is invalid or the function does not exist.
L_0001e3b4:
    cmp ebx, 0x10
    jae short L_0001e3d6
    shl ebx, 1
    shl ebx, 1
    mov ebx, dword ptr [ebx + s_ail_driver_image]
    cmp ebx, 0
    je short L_0001e3d6
L_0001e3c8:
    mov ecx, dword ptr [ebx]
    db 03bh, 0c8h    ; cmp ecx, eax (WASM encodes it differently)
    je short L_0001e3dc
    add ebx, 8
    cmp ecx, -1
    jne short L_0001e3c8
L_0001e3d6:
    mov eax, 0
    ret
L_0001e3dc:
    mov eax, dword ptr [ebx + 4]
    ret
; AIL helper: calls a driver function. The function number is in eax, the driver handle is the first stack argument
; (the caller's arguments stay on the stack, so the driver function sees them as its own); it looks the function up
; (above) and JUMPS to it, or just returns 0 when the driver does not provide it. All ail_* entries below are two-
; instruction stubs "mov eax, <function number> / jmp dispatch"; the numbers are those of the Miles Audio Interface
; Library 2.x driver interface.
L_0001e3e0:
    db 08bh, 0dch    ; mov ebx, esp (WASM encodes it differently)
    mov ebx, dword ptr [ebx + 4]
    call L_0001e3b4
    cmp eax, 0
    je short L_0001e3f1
    jmp eax
L_0001e3f1:
    ret
; AIL timer interrupt service routine (installed on INT 8 by the install helper below): saves all registers, loads
; DS/ES from the saved DS, guards against re-entry (s_ail_timer_busy), then walks the 17 timer slots: for every
; running timer it adds the PIT period to the elapsed counter and, when the timer period has passed, subtracts it
; and calls the timer callback (the re-entry guard is released first for the system slot). Ends with the EOI to the
; interrupt controller (out 20h) and iretd.
L_0001e3f2:
    pushad
    push ds
    push es
    push fs
    push gs
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    cld
    mov ds, word ptr cs:[s_ail_ds_selector]
    mov es, word ptr cs:[s_ail_ds_selector]
    cmp word ptr [s_ail_timer_busy], 0
    je short L_0001e418
    jmp short L_0001e497
L_0001e418:
    mov word ptr [s_ail_timer_busy], 1
    mov dword ptr [s_ail_timer_index], 0
L_0001e42b:
    mov esi, dword ptr [s_ail_timer_index]
    shl esi, 1
    cmp word ptr [esi + s_ail_timer_state], 2
    jne short L_0001e47f
    shl esi, 1
    mov eax, dword ptr [esi + s_ail_timer_accum]
    add eax, dword ptr [s_ail_timer_quantum]
    cmp eax, dword ptr [esi + s_ail_timer_period]
    jae short L_0001e45b
    mov dword ptr [esi + s_ail_timer_accum], eax
    jmp short L_0001e47f
L_0001e45b:
    sub eax, dword ptr [esi + s_ail_timer_period]
    mov dword ptr [esi + s_ail_timer_accum], eax
    cmp dword ptr [s_ail_timer_index], 0x10
    jb short L_0001e479
    mov word ptr [s_ail_timer_busy], 0
L_0001e479:
    call dword ptr [esi + s_ail_timer_callback]
L_0001e47f:
    inc dword ptr [s_ail_timer_index]
    cmp dword ptr [s_ail_timer_index], 0x10
    jbe short L_0001e42b
    mov word ptr [s_ail_timer_busy], 0
L_0001e497:
    db 08bh, 0e5h    ; mov esp, ebp (WASM encodes it differently)
    pop gs
    pop fs
    pop es
    pop ds
    popad
    push eax
    mov al, 0x20
    out 0x20, al
    pop eax
    iretd
; AIL helper: callback of the system timer slot, chains to the original INT 8 handler: patches the saved return
; frame so that the "return" of the interrupt jumps to the old BIOS / DOS handler (s_ail_old_int8_off/sel), then
; unwinds the registers.
L_0001e4a7:
    mov ecx, dword ptr [s_ail_old_int8_off]
    mov eax, dword ptr [s_ail_old_int8_sel]
    db 08bh, 0e5h    ; mov esp, ebp (WASM encodes it differently)
    xchg dword ptr [ebp + 0x28], ecx
    xchg dword ptr [ebp + 0x2c], eax
    pop gs
    pop fs
    pop es
    pop ds
    pop edi
    pop esi
    pop ebp
    pop ebx
    pop ebx
    pop edx
    retf
; AIL helper: resets the timer tables. Interrupts off; sets the current PIT period to -1 (unknown), clears the
; status words, the elapsed counters and the period array of all 17 timer slots (16 user timers + the system slot).
L_0001e4c7:
    push esi
    push edi
    push es
    pushfd
    cli
    push ds
    pop es
    cld
    mov dword ptr [s_ail_timer_quantum], 0xffffffff
    mov edi, offset s_ail_timer_state
    mov ecx, 0x11
    mov eax, 0
    rep stosw
    mov edi, offset s_ail_timer_accum
    mov ecx, 0x11
    rep stosd
    mov edi, offset s_ail_timer_period
    mov ecx, 0x11
    rep stosd
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e50e
    sti
L_0001e50e:
    pop ebp
    popfd
    pop es
    pop edi
    pop esi
    ret
; AIL helper: installs the timer interrupt. Saves the old INT 8 vector (DOS function 35h) in s_ail_old_int8_off/sel,
; sets the system timer callback and installs the AIL interrupt service routine on INT 8 (DOS function 25h).
L_0001e514:
    push esi
    push edi
    pushfd
    cli
    mov eax, 8
    mov ah, 0x35
    push es
    int 0x21
    mov dx, es
    pop es
    mov dword ptr [s_ail_old_int8_off], ebx
    mov dword ptr [s_ail_old_int8_sel], edx
    mov ebx, offset L_0001e4a7
    mov dword ptr [s_ail_isr_chain], ebx
    mov eax, 8
    mov edx, offset L_0001e3f2
    mov bx, cs
    mov ah, 0x25
    push ds
    db 066h, 08eh, 0dbh    ; mov ds, bx (WASM encodes it differently)
    int 0x21
    pop ds
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e55e
    sti
L_0001e55e:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; AIL helper: removes the timer interrupt: puts the saved original INT 8 vector back (DOS function 25h).
L_0001e563:
    push esi
    push edi
    pushfd
    cli
    mov dword ptr [s_ail_timer_index], 0xffffffff
    mov eax, 8
    mov edx, dword ptr [s_ail_old_int8_off]
    mov ebx, dword ptr [s_ail_old_int8_sel]
    mov ah, 0x25
    push ds
    db 066h, 08eh, 0dbh    ; mov ds, bx (WASM encodes it differently)
    int 0x21
    pop ds
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e596
    sti
L_0001e596:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; AIL helper (stack arg: reload value): programs PIT channel 0 (command 36h on port 43h: mode 3, 16-bit) with the
; given reload value (low byte, then high byte on port 40h) and remembers it in s_ail_pit_reload. Interrupts are
; disabled during the sequence.
L_0001e59b:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov al, 0x36
    out 0x43, al
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [s_ail_pit_divisor], eax
    jmp short L_0001e5b0
L_0001e5b0:
    out 0x40, al
    db 08ah, 0c4h    ; mov al, ah (WASM encodes it differently)
    jmp short L_0001e5b6
L_0001e5b6:
    out 0x40, al
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e5c3
    sti
L_0001e5c3:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (stack arg: period value): converts a period given in the AIL timer units to a PIT reload value (value
; * 10000 / 8380 for values below 0xD68D, else 0 = the full 65536 count) and programs it through the helper above.
L_0001e5c9:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    mov eax, 0
    cmp dword ptr [ebp + 8], 0xd68d
    jae short L_0001e5ed
    mov eax, dword ptr [ebp + 8]
    mov ebx, 0x20bc
    mov ecx, 0x2710
    mul ecx
    div ebx
L_0001e5ed:
    push eax
    call L_0001e59b
    add esp, 4
    pop edi
    pop esi
    leave
    ret
; AIL helper: recomputes the base timer rate. Finds the smallest period of all running timers, and when it differs
; from the current PIT period, reprograms the PIT and clears the elapsed counters.
L_0001e5fa:
    push esi
    push edi
    push es
    pushfd
    cli
    cld
    mov dword ptr [s_ail_min_period], 0xffffffff
    mov esi, 0
L_0001e60f:
    db 08bh, 0deh    ; mov ebx, esi (WASM encodes it differently)
    shl ebx, 1
    cmp word ptr [ebx + s_ail_timer_state], 0
    je short L_0001e631
    mov eax, dword ptr [ebx*2 + s_ail_timer_period]
    cmp eax, dword ptr [s_ail_min_period]
    jae short L_0001e631
    mov dword ptr [s_ail_min_period], eax
L_0001e631:
    inc esi
    cmp esi, 0x10
    jbe short L_0001e60f
    mov eax, dword ptr [s_ail_min_period]
    cmp eax, dword ptr [s_ail_timer_quantum]
    je short L_0001e66f
    mov dword ptr [s_ail_timer_index], 0xffffffff
    mov dword ptr [s_ail_timer_quantum], eax
    push eax
    call L_0001e5c9
    add esp, 4
    mov edi, offset s_ail_timer_accum
    mov ecx, 0x11
    mov eax, 0
    push ds
    pop es
    rep stosd
L_0001e66f:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e67a
    sti
L_0001e67a:
    pop ebp
    popfd
    pop es
    pop edi
    pop esi
    ret
; ail_startup - initialises the AIL run-time. Saves DS (the timer ISR needs it), clears the timer count, the driver
; table and the per-driver tables (timer handles set to -1, init flags cleared). Callers: snd_music_init,
; snd_sfx_init.
ail_startup:
    push esi
    push edi
    push es
    pushfd
    cli
    mov word ptr [s_ail_ds_selector], ds
    mov es, word ptr [s_ail_ds_selector]
    mov word ptr [s_ail_timer_count], 0
    mov word ptr [s_ail_timer_busy], 0
    cld
    mov edi, offset s_ail_driver_image
    mov ecx, 0x10
    mov eax, 0
    rep stosd
    mov edi, offset s_ail_driver_timer
    mov ecx, 0x10
    mov eax, 0xffffffff
    rep stosd
    mov edi, offset s_ail_driver_inited
    mov ecx, 0x10
    mov eax, 0
    rep stosd
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e6e4
    sti
L_0001e6e4:
    pop ebp
    popfd
    pop es
    pop edi
    pop esi
    ret
; ail_shutdown - shuts the AIL run-time down: for every registered driver releases its timer and calls the driver
; shutdown function (0x68), then releases all timers (restores INT 8 and the PIT). Callers: snd_music_init /
; snd_sfx_init (error paths), sys_shutdown_devices, mouse_reset.
ail_shutdown:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov dword ptr [s_ail_loop_index], 0
L_0001e6fb:
    mov esi, dword ptr [s_ail_loop_index]
    shl esi, 2
    mov edx, dword ptr [esi + s_ail_driver_timer]
    mov eax, dword ptr [esi + s_ail_driver_image]
    cmp eax, 0
    je short L_0001e734
    cmp edx, -1
    je short L_0001e723
    push edx
    call L_0001e809
    add esp, 4
L_0001e723:
    push dword ptr [ebp + 8]
    push dword ptr [s_ail_loop_index]
    call L_0001ebb6
    add esp, 8
L_0001e734:
    inc dword ptr [s_ail_loop_index]
    cmp dword ptr [s_ail_loop_index], 0x10
    jne short L_0001e6fb
    call L_0001e856
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e753
    sti
L_0001e753:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (timer service): registers a timer. Stack arg: callback pointer. Returns the handle 0..15 of the first
; free slot (status 0) or -1 when all are used. The first timer registered resets the tables, installs the INT 8
; handler and starts the system timer slot with the default period 0xD68D.
L_0001e759:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, 0
L_0001e765:
    cmp word ptr [ebx + s_ail_timer_state], 0
    je short L_0001e77e
    add ebx, 2
    cmp ebx, 0x20
    jb short L_0001e765
    mov eax, 0xffffffff
    jmp short L_0001e7f8
L_0001e77e:
    db 08bh, 0c3h    ; mov eax, ebx (WASM encodes it differently)
    shr eax, 1
    mov word ptr [ebx + s_ail_timer_state], 1
    mov esi, dword ptr [ebp + 8]
    shl ebx, 1
    mov dword ptr [ebx + s_ail_timer_callback], esi
    mov dword ptr [ebx + s_ail_timer_period], 0xffffffff
    inc word ptr [s_ail_timer_count]
    org $
    cmp word ptr [s_ail_timer_count], 1
    jne short L_0001e7f8
    push eax
    call L_0001e4c7
    mov word ptr [s_ail_timer_hooked], 1
    call L_0001e514
    push 0xd68d
    push 0x10
    call L_0001e925
    add esp, 8
    push 0x10
    call L_0001e87b
    add esp, 4
    pop eax
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    shl ebx, 1
    mov word ptr [ebx + s_ail_timer_state], 1
    shl ebx, 1
    mov dword ptr [ebx + s_ail_timer_period], 0xffffffff
L_0001e7f8:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e803
    sti
L_0001e803:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (timer service): releases a timer handle (stack arg). Clears its status, decrements the timer count
; and, when the last timer is gone, restores the PIT to the default rate and uninstalls the INT 8 handler.
L_0001e809:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    cmp ebx, -1
    je short L_0001e845
    shl ebx, 1
    cmp word ptr [ebx + s_ail_timer_state], 0
    je short L_0001e845
    mov word ptr [ebx + s_ail_timer_state], 0
    dec word ptr [s_ail_timer_count]
    jne short L_0001e845
    push 0
    call L_0001e59b
    add esp, 4
    call L_0001e563
L_0001e845:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e850
    sti
L_0001e850:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (timer service): releases all 16 timers (handles 15 down to 0).
L_0001e856:
    push esi
    push edi
    pushfd
    cli
    mov esi, 0xf
L_0001e85f:
    push esi
    call L_0001e809
    add esp, 4
    dec esi
    jge short L_0001e85f
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e876
    sti
L_0001e876:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; AIL helper (timer service): starts a timer: status 1 (allocated) becomes 2 (running). Stack arg: handle. An
; unnamed variant that follows starts all timers (handles 15 down to 0).
L_0001e87b:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    cmp word ptr [ebx + s_ail_timer_state], 1
    jne short L_0001e89a
    mov word ptr [ebx + s_ail_timer_state], 2
L_0001e89a:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e8a5
    sti
L_0001e8a5:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
    push esi
    push edi
    pushfd
    cli
    mov esi, 0xf
L_0001e8b4:
    push esi
    call L_0001e87b
    add esp, 4
    dec esi
    jge short L_0001e8b4
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e8cb
    sti
L_0001e8cb:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
L_0001e8d0:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    cmp word ptr [ebx + s_ail_timer_state], 2
    jne short L_0001e8ef
    mov word ptr [ebx + s_ail_timer_state], 1
L_0001e8ef:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e8fa
    sti
L_0001e8fa:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
    push esi
    push edi
    pushfd
    cli
    mov esi, 0xf
L_0001e909:
    push esi
    call L_0001e8d0
    add esp, 4
    dec esi
    jge short L_0001e909
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e920
    sti
L_0001e920:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; AIL helper (timer service): sets the period of a timer. Stack args: handle, period (PIT units). Stores the period,
; clears the elapsed counter and recomputes the base rate. The status of the timer is preserved.
L_0001e925:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    movzx eax, word ptr [ebx + s_ail_timer_state]
    push eax
    mov word ptr [ebx + s_ail_timer_state], 1
    shl ebx, 1
    mov eax, dword ptr [ebp + 0xc]
    mov dword ptr [ebx + s_ail_timer_period], eax
    mov dword ptr [ebx + s_ail_timer_accum], 0
    call L_0001e5fa
    pop eax
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    mov word ptr [ebx + s_ail_timer_state], ax
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e974
    sti
L_0001e974:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (timer service): sets the rate of a timer in Hz. Stack args: handle, frequency. Period = 1000000 /
; frequency, passed to the period routine above.
L_0001e97a:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov edx, 0
    mov eax, 0xf4240
    mov ebx, dword ptr [ebp + 0xc]
    div ebx
    push eax
    push dword ptr [ebp + 8]
    call L_0001e925
    add esp, 8
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e9a7
    sti
L_0001e9a7:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    cmp dword ptr [ebp + 0xc], 0
    jne short L_0001e9c1
    mov eax, 0xd68d
    jmp short L_0001e9d5
L_0001e9c1:
    mov eax, 0x2710
    mov edx, 0
    mov ebx, 0x2e9c
    mul dword ptr [ebp + 0xc]
    div ebx
L_0001e9d5:
    push eax
    push dword ptr [ebp + 8]
    call L_0001e925
    add esp, 8
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001e9ec
    sti
L_0001e9ec:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
L_0001e9f2:
    push esi
    push edi
    pushfd
    cli
    mov eax, dword ptr [s_ail_pit_divisor]
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001ea06
    sti
L_0001ea06:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; ail_register_driver - registers a loaded driver image in the first free of 16 slots. The image must carry the
; "Copy" signature at +4 and a version not above s_ail_driver_limit; its function table is queried. Stack arg:
; driver image. Result: handle 0..15, or -1. Callers: snd_music_init, snd_sfx_init.
ail_register_driver:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov dword ptr [s_ail_loop_index], 0
L_0001ea1c:
    mov esi, dword ptr [s_ail_loop_index]
    shl esi, 1
    shl esi, 1
    mov eax, dword ptr [esi + s_ail_driver_image]
    cmp eax, 0
    je short L_0001ea47
    inc dword ptr [s_ail_loop_index]
    cmp dword ptr [s_ail_loop_index], 0x10
    jne short L_0001ea1c
    mov eax, 0xffffffff
    jmp short L_0001ea89
L_0001ea47:
    mov edi, dword ptr [ebp + 8]
    mov eax, 0xffffffff
    cmp dword ptr [edi + 4], 0x79706f43
    jne short L_0001ea89
    mov edi, dword ptr [edi]
    mov dword ptr [esi + s_ail_driver_image], edi
    push dword ptr [s_ail_loop_index]
    call L_0001eac8
    add esp, 4
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    cmp eax, 0
    mov eax, 0xffffffff
    je short L_0001ea89
    mov edx, dword ptr [edi]
    cmp edx, dword ptr [s_ail_max_drvr_size]
    ja short L_0001ea89
    mov eax, dword ptr [s_ail_loop_index]
L_0001ea89:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001ea94
    sti
L_0001ea94:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; ail_release_driver_handle - frees a driver slot (handle < 16) by clearing its table entry. Callers:
; snd_music_shutdown, snd_sfx_shutdown.
ail_release_driver_handle:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    cmp ebx, 0x10
    jae short L_0001eab7
    shl ebx, 1
    shl ebx, 1
    mov dword ptr [ebx + s_ail_driver_image], 0
L_0001eab7:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001eac2
    sti
L_0001eac2:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; ail_describe_driver - returns a pointer to the driver information record (driver function 0x64, with a callback
; that returns the PIT reload value); word 1 of the record is the driver type, 2 = digital sound. Stack arg: handle.
; Callers: snd_music_init, snd_sfx_init.
L_0001eac8:
ail_describe_driver:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    mov eax, offset L_0001e9f2
    push eax
    push dword ptr [ebp + 8]
    mov eax, 0x64
    call L_0001e3e0
    add esp, 8
    pop edi
    pop esi
    leave
    ret
; ail_detect_device - driver function 0x65: asks the driver to detect the sound hardware at the given I/O port, IRQ
; and DMA values. Stack args: handle and four hardware values (I/O port, IRQ, DMA and one more). Result: non-zero
; when found.
ail_detect_device:
    mov eax, 0x65
    jmp near ptr L_0001e3e0
; ail_init_driver - initialises the driver (function 0x66) with I/O address, IRQ, DMA values. When the driver asks
; for a service timer (info record +0x20 = rate, and function 0x67 present) a timer is registered, set to that rate
; and started after the init call. Stack args: handle and the same four hardware values as ail_detect_device.
ail_init_driver:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    cmp dword ptr [ebp + 8], 0x10
    jae near ptr L_0001eba5
    mov dword ptr [s_ail_service_timer], 0xffffffff
    push dword ptr [ebp + 8]
    call L_0001eac8
    add esp, 4
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov esi, dword ptr [edi + 0x20]
    cmp esi, -1
    je short L_0001eb61
    mov eax, 0x67
    mov ebx, dword ptr [ebp + 8]
    call L_0001e3b4
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    cmp ebx, 0
    je short L_0001eb61
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    push edi
    call L_0001e759
    add esp, 4
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    shl ebx, 1
    mov dword ptr [ebx + s_ail_driver_timer], eax
    mov dword ptr [s_ail_service_timer], eax
    push esi
    push dword ptr [s_ail_service_timer]
    call L_0001e97a
    add esp, 8
L_0001eb61:
    push dword ptr [ebp + 0x18]
    push dword ptr [ebp + 0x14]
    push dword ptr [ebp + 0x10]
    push dword ptr [ebp + 0xc]
    push dword ptr [ebp + 8]
    mov eax, 0x66
    call L_0001e3e0
    add esp, 0x14
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    shl ebx, 1
    mov dword ptr [ebx + s_ail_driver_inited], 1
    cmp dword ptr [s_ail_service_timer], -1
    je short L_0001eba5
    push dword ptr [s_ail_service_timer]
    org $
    call L_0001e87b
    add esp, 4
L_0001eba5:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0001ebb0
    sti
L_0001ebb0:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper: shuts one driver down. Stack arg: driver handle. If the driver was initialised, releases its service
; timer (when it had one) and calls driver function 0x68 (shutdown).
L_0001ebb6:
    db 08bh, 0dch    ; mov ebx, esp (WASM encodes it differently)
    mov ebx, dword ptr [ebx + 4]
    cmp ebx, 0x10
    jae short L_0001ebf2
    shl ebx, 1
    shl ebx, 1
    mov edx, 0
    xchg dword ptr [ebx + s_ail_driver_inited], edx
    cmp edx, 0
    je short L_0001ebf2
    mov edx, dword ptr [ebx + s_ail_driver_timer]
    cmp edx, -1
    je short L_0001ebe8
    push edx
    call L_0001e809
    add esp, 4
L_0001ebe8:
    mov eax, 0x68
    jmp near ptr L_0001e3e0
L_0001ebf2:
    ret
    mov eax, 0x78
    jmp near ptr L_0001e3e0
    mov eax, 0x79
    jmp near ptr L_0001e3e0
    mov eax, 0x86
    jmp near ptr L_0001e3e0
    mov eax, 0x7a
    jmp near ptr L_0001e3e0
; ail_register_sound_buffer - digital driver function 0x7b: hands the prepared sample buffer to the driver (driver,
; buffer, size, -1) before playback starts. Caller: snd_sfx_play.
ail_register_sound_buffer:
    mov eax, 0x7b
    jmp near ptr L_0001e3e0
; ail_format_voc_file - digital driver function 0x85: prepares a VOC sound (driver, VOC data, block -1 = from the
; first block) for playback. Caller: snd_sfx_play.
ail_format_voc_file:
    mov eax, 0x85
    jmp near ptr L_0001e3e0
; ail_digital_playback_status - digital driver function 0x7c: playback status; the game treats 2 as "playing".
; Callers: snd_sfx_is_playing, snd_sfx_stop, snd_sfx_set_enabled.
ail_digital_playback_status:
    mov eax, 0x7c
    jmp near ptr L_0001e3e0
; ail_start_digital_playback - digital driver function 0x7d: starts playback of the prepared sample. Caller:
; snd_sfx_play.
ail_start_digital_playback:
    mov eax, 0x7d
    jmp near ptr L_0001e3e0
; ail_stop_digital_playback - digital driver function 0x7e: stops the sample that is playing. Callers: snd_sfx_stop,
; snd_sfx_set_enabled.
ail_stop_digital_playback:
    mov eax, 0x7e
    jmp near ptr L_0001e3e0
    mov eax, 0x7f
    jmp near ptr L_0001e3e0
    mov eax, 0x80
    jmp near ptr L_0001e3e0
    mov eax, 0x81
    jmp near ptr L_0001e3e0
    mov eax, 0x82
    jmp near ptr L_0001e3e0
    mov eax, 0x83
    jmp near ptr L_0001e3e0
    mov eax, 0x84
    jmp near ptr L_0001e3e0
; ail_state_table_size - music driver function 0x96: size in bytes of the state table of one sequence. Caller:
; snd_music_init.
ail_state_table_size:
    mov eax, 0x96
    jmp near ptr L_0001e3e0
; ail_register_sequence - music driver function 0x97: creates a sequence from XMIDI data. Stack args: driver, state
; area, sequence number, XMIDI data, 0. Result: sequence handle or -1. Caller: snd_music_load_song.
ail_register_sequence:
    mov eax, 0x97
    jmp near ptr L_0001e3e0
; ail_release_sequence_handle - music driver function 0x98: frees a sequence handle. Callers:
; snd_music_release_song, snd_music_release_all.
ail_release_sequence_handle:
    mov eax, 0x98
    jmp near ptr L_0001e3e0
; ail_default_timbre_cache_size - music driver function 0x99: size of the timbre (instrument) cache the driver
; wants. Caller: snd_music_init.
ail_default_timbre_cache_size:
    mov eax, 0x99
    jmp near ptr L_0001e3e0
; ail_define_timbre_cache - music driver function 0x9a: gives the driver its timbre cache buffer. Caller:
; snd_music_init.
ail_define_timbre_cache:
    mov eax, 0x9a
    jmp near ptr L_0001e3e0
; ail_timbre_request - music driver function 0x9b: returns the next instrument (bank << 8 | patch) that the sequence
; still needs, or 0xFFFF when none. Caller: snd_music_load_song.
ail_timbre_request:
    mov eax, 0x9b
    jmp near ptr L_0001e3e0
; ail_install_timbre - music driver function 0x9c: installs an instrument. Stack args: driver, bank, patch, data
; pointer (found in the SAMPLE.AD directory). Caller: snd_music_load_song.
ail_install_timbre:
    mov eax, 0x9c
    jmp near ptr L_0001e3e0
    mov eax, 0x9d
    jmp near ptr L_0001e3e0
    mov eax, 0x9e
    jmp near ptr L_0001e3e0
    mov eax, 0x9f
    jmp near ptr L_0001e3e0
; ail_start_sequence - music driver function 0xaa: starts a sequence (driver, handle). Callers: snd_music_start,
; snd_music_start_fade_in, snd_music_stop.
ail_start_sequence:
    mov eax, 0xaa
    jmp near ptr L_0001e3e0
; ail_stop_sequence - music driver function 0xab: stops a sequence (driver, handle). Caller: snd_music_stop.
ail_stop_sequence:
    mov eax, 0xab
    jmp near ptr L_0001e3e0
; ail_resume_sequence - music driver function 0xad: resumes a stopped sequence that is already loaded (driver,
; handle). Caller: snd_music_switch.
ail_resume_sequence:
    mov eax, 0xad
    jmp near ptr L_0001e3e0
; ail_sequence_status - music driver function 0xae: status of a sequence (driver, handle); 0 or 2 mean not playing
; (free / done).
ail_sequence_status:
    mov eax, 0xae
    jmp near ptr L_0001e3e0
; ail_sequence_volume - music driver function 0xaf: current volume of the sequence (driver, handle); 0 when a fade-
; out has finished.
ail_sequence_volume:
    mov eax, 0xaf
    jmp near ptr L_0001e3e0
    mov eax, 0xb0
    jmp near ptr L_0001e3e0
; ail_set_sequence_volume - music driver function 0xb1: sets the sequence volume. Stack args: driver, handle,
; volume, fade time in ms.
ail_set_sequence_volume:
    mov eax, 0xb1
    jmp near ptr L_0001e3e0
; ail_set_sequence_tempo - music driver function 0xb2: sets the playback tempo in percent. Stack args: driver,
; handle, tempo, time in ms.
ail_set_sequence_tempo:
    mov eax, 0xb2
    jmp near ptr L_0001e3e0
    mov eax, 0xb3
    jmp near ptr L_0001e3e0
    mov eax, 0xb4
    jmp near ptr L_0001e3e0
    mov eax, 0xb5
    jmp near ptr L_0001e3e0
    mov eax, 0xb6
    jmp near ptr L_0001e3e0
    mov eax, 0xb7
    jmp near ptr L_0001e3e0
    mov eax, 0xb9
    jmp near ptr L_0001e3e0
    mov eax, 0xba
    jmp near ptr L_0001e3e0
    mov eax, 0xbb
    jmp near ptr L_0001e3e0
    mov eax, 0xbc
    jmp near ptr L_0001e3e0
    mov eax, 0xbd
    jmp near ptr L_0001e3e0
    mov eax, 0xbe
    jmp near ptr L_0001e3e0
    mov eax, 0xbf
    jmp near ptr L_0001e3e0
    mov eax, 0xc0
    jmp near ptr L_0001e3e0
    mov eax, 0xc1
    jmp near ptr L_0001e3e0
    mov eax, 0xc2
    jmp near ptr L_0001e3e0
_TEXT ends
end
