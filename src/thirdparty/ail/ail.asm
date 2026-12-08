; @fragment CODE1:a1e3b4:1
; a1e3b4.asm - CODE.1 assembler module: the Miles AIL sound library run-time (2591 bytes of code); twin of the AIL
; part of CODE.2 a45680.asm (CODE.1 loads the LX driver images with the C function pf_audio_load_driver).
; Entry points: ail_* (driver registration and calls, see below).
; The AIL (Audio Interface Library, Miles Design, version 2.x) run-time that the game links for its sound drivers: a
; driver is a 32-bit image (A32*.DLL style, loaded by pf_audio_load_driver in CODE.2) with a table of numbered functions; the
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
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
public pf_audio_startup
public pf_audio_shutdown
public pf_audio_register_driver
public pf_audio_release_driver
public pf_audio_describe_driver
public pf_audio_detect_device
public pf_audio_init_driver
public pf_audio_play_voc_file
public pf_audio_format_voc_file
public pf_audio_digital_status
public pf_audio_start_digital
public pf_audio_stop_digital
public pf_audio_state_table_size
public pf_audio_register_sequence
public pf_audio_release_sequence
public pf_audio_timbre_cache_size
public pf_audio_define_timbre_cache
public pf_audio_timbre_request
public pf_audio_install_timbre
public pf_audio_start_sequence
public pf_audio_stop_sequence
public pf_audio_resume_sequence
public pf_audio_sequence_status
public pf_audio_sequence_volume
public pf_audio_set_sequence_volume
public pf_audio_set_sequence_tempo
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
; pf_audio_startup - initialises the AIL run-time. Saves DS (the timer ISR needs it), clears the timer count, the driver
; table and the per-driver tables (timer handles set to -1, init flags cleared). Callers: snd_music_init,
; snd_sfx_init.
pf_audio_startup:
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
; pf_audio_shutdown - shuts the AIL run-time down: for every registered driver releases its timer and calls the driver
; shutdown function (0x68), then releases all timers (restores INT 8 and the PIT). Callers: snd_music_init /
; snd_sfx_init (error paths), sys_shutdown_devices, pf_mouse_reset.
pf_audio_shutdown:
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
; pf_audio_register_driver - registers a loaded driver image in the first free of 16 slots. The image must carry the
; "Copy" signature at +4 and a version not above s_ail_driver_limit; its function table is queried. Stack arg:
; driver image. Result: handle 0..15, or -1. Callers: snd_music_init, snd_sfx_init.
pf_audio_register_driver:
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
; pf_audio_release_driver - frees a driver slot (handle < 16) by clearing its table entry. Callers:
; snd_music_shutdown, snd_sfx_shutdown.
pf_audio_release_driver:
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
; pf_audio_describe_driver - returns a pointer to the driver information record (driver function 0x64, with a callback
; that returns the PIT reload value); word 1 of the record is the driver type, 2 = digital sound. Stack arg: handle.
; Callers: snd_music_init, snd_sfx_init.
L_0001eac8:
pf_audio_describe_driver:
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
; pf_audio_detect_device - driver function 0x65: asks the driver to detect the sound hardware at the given I/O port, IRQ
; and DMA values. Stack args: handle and four hardware values (I/O port, IRQ, DMA and one more). Result: non-zero
; when found.
pf_audio_detect_device:
    mov eax, 0x65
    jmp near ptr L_0001e3e0
; pf_audio_init_driver - initialises the driver (function 0x66) with I/O address, IRQ, DMA values. When the driver asks
; for a service timer (info record +0x20 = rate, and function 0x67 present) a timer is registered, set to that rate
; and started after the init call. Stack args: handle and the same four hardware values as pf_audio_detect_device.
pf_audio_init_driver:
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
; pf_audio_play_voc_file - digital driver function 0x7b: hands the prepared sample buffer to the driver (driver,
; buffer, size, -1) before playback starts. Caller: snd_sfx_play.
pf_audio_play_voc_file:
    mov eax, 0x7b
    jmp near ptr L_0001e3e0
; pf_audio_format_voc_file - digital driver function 0x85: prepares a VOC sound (driver, VOC data, block -1 = from the
; first block) for playback. Caller: snd_sfx_play.
pf_audio_format_voc_file:
    mov eax, 0x85
    jmp near ptr L_0001e3e0
; pf_audio_digital_status - digital driver function 0x7c: playback status; the game treats 2 as "playing".
; Callers: snd_sfx_is_playing, snd_sfx_stop, snd_sfx_set_enabled.
pf_audio_digital_status:
    mov eax, 0x7c
    jmp near ptr L_0001e3e0
; pf_audio_start_digital - digital driver function 0x7d: starts playback of the prepared sample. Caller:
; snd_sfx_play.
pf_audio_start_digital:
    mov eax, 0x7d
    jmp near ptr L_0001e3e0
; pf_audio_stop_digital - digital driver function 0x7e: stops the sample that is playing. Callers: snd_sfx_stop,
; snd_sfx_set_enabled.
pf_audio_stop_digital:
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
; pf_audio_state_table_size - music driver function 0x96: size in bytes of the state table of one sequence. Caller:
; snd_music_init.
pf_audio_state_table_size:
    mov eax, 0x96
    jmp near ptr L_0001e3e0
; pf_audio_register_sequence - music driver function 0x97: creates a sequence from XMIDI data. Stack args: driver, state
; area, sequence number, XMIDI data, 0. Result: sequence handle or -1. Caller: snd_music_load_song.
pf_audio_register_sequence:
    mov eax, 0x97
    jmp near ptr L_0001e3e0
; pf_audio_release_sequence - music driver function 0x98: frees a sequence handle. Callers:
; snd_music_release_song, snd_music_release_all.
pf_audio_release_sequence:
    mov eax, 0x98
    jmp near ptr L_0001e3e0
; pf_audio_timbre_cache_size - music driver function 0x99: size of the timbre (instrument) cache the driver
; wants. Caller: snd_music_init.
pf_audio_timbre_cache_size:
    mov eax, 0x99
    jmp near ptr L_0001e3e0
; pf_audio_define_timbre_cache - music driver function 0x9a: gives the driver its timbre cache buffer. Caller:
; snd_music_init.
pf_audio_define_timbre_cache:
    mov eax, 0x9a
    jmp near ptr L_0001e3e0
; pf_audio_timbre_request - music driver function 0x9b: returns the next instrument (bank << 8 | patch) that the sequence
; still needs, or 0xFFFF when none. Caller: snd_music_load_song.
pf_audio_timbre_request:
    mov eax, 0x9b
    jmp near ptr L_0001e3e0
; pf_audio_install_timbre - music driver function 0x9c: installs an instrument. Stack args: driver, bank, patch, data
; pointer (found in the SAMPLE.AD directory). Caller: snd_music_load_song.
pf_audio_install_timbre:
    mov eax, 0x9c
    jmp near ptr L_0001e3e0
    mov eax, 0x9d
    jmp near ptr L_0001e3e0
    mov eax, 0x9e
    jmp near ptr L_0001e3e0
    mov eax, 0x9f
    jmp near ptr L_0001e3e0
; pf_audio_start_sequence - music driver function 0xaa: starts a sequence (driver, handle). Callers: snd_music_start,
; snd_music_start_fade_in, snd_music_stop.
pf_audio_start_sequence:
    mov eax, 0xaa
    jmp near ptr L_0001e3e0
; pf_audio_stop_sequence - music driver function 0xab: stops a sequence (driver, handle). Caller: snd_music_stop.
pf_audio_stop_sequence:
    mov eax, 0xab
    jmp near ptr L_0001e3e0
; pf_audio_resume_sequence - music driver function 0xad: resumes a stopped sequence that is already loaded (driver,
; handle). Caller: snd_music_switch.
pf_audio_resume_sequence:
    mov eax, 0xad
    jmp near ptr L_0001e3e0
; pf_audio_sequence_status - music driver function 0xae: status of a sequence (driver, handle); 0 or 2 mean not playing
; (free / done).
pf_audio_sequence_status:
    mov eax, 0xae
    jmp near ptr L_0001e3e0
; pf_audio_sequence_volume - music driver function 0xaf: current volume of the sequence (driver, handle); 0 when a fade-
; out has finished.
pf_audio_sequence_volume:
    mov eax, 0xaf
    jmp near ptr L_0001e3e0
    mov eax, 0xb0
    jmp near ptr L_0001e3e0
; pf_audio_set_sequence_volume - music driver function 0xb1: sets the sequence volume. Stack args: driver, handle,
; volume, fade time in ms.
pf_audio_set_sequence_volume:
    mov eax, 0xb1
    jmp near ptr L_0001e3e0
; pf_audio_set_sequence_tempo - music driver function 0xb2: sets the playback tempo in percent. Stack args: driver,
; handle, tempo, time in ms.
pf_audio_set_sequence_tempo:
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
; @modular CODE2
; Lane 5.V: this file holds only the AIL part of CODE.2's module a45680 (its data, the run-time's code from 45870h to
; 469a7h).  The engine routines that came before and after it in the module are src/engine/view/x86/vmath.asm (the
; fixed-point and projection helpers, 45680h) and src/engine/view/x86/sprscale.asm (math_abs and the scaled sprite
; drawer with its data, 469a7h); the module's text is the fragments 1 .. 11 of the three files in order
; (link/exact/CODE2/a45680.lst), the modular build links the three objects one behind the other.
; @fragment CODE2:a45680:1
; a45680.asm - CODE.2 assembler module: fixed-point helpers of the 3D view, the Miles AIL sound library run-time,
; math_abs and the scaled sprite drawer (7286 bytes of code).
; Entry points: fixed_mul_trig, fixed_mul_frac, view_hit_column_height, view_project_point (3D projection helpers),
; ail_* (sound driver loading and calls, see below), math_abs, view_draw_scaled_sprite (called from
; view_draw_sprites). CODE.1 twin of the AIL part: a1e3b4.asm. The _ail_* labels are the same entry points under the
; C name (leading underscore).
; The AIL (Audio Interface Library, Miles Design, version 2.x) run-time that the game links for its sound drivers: a
; driver is a 32-bit image (A32*.DLL style, loaded by pf_audio_load_driver in CODE.2) with a table of numbered functions; the
; ail_* entry points below are stubs that put the function number in eax and jump to the dispatcher. The timer
; services (16 user timers plus a system slot driven by one PIT channel 0 interrupt on INT 8) serve the drivers'
; callbacks. Entries without a name belong to AIL calls the game never makes.
; Instructions written as `db` are encodings the original assembler chose and WASM does not (comment: the instruction).
; `org` lines are object record boundaries: the linker writes the relocation records of the executable in the order
; of the object records, so the code is laid out in the record order of the original object.
.386p
DGROUP group CONST, _DATA
_TEXT segment para public use32 'CODE'
_TEXT ends
extrn strcmp:near
extrn res_get:near
extrn memset:near
extrn pf_mem_alloc:near
extrn pf_video_set_plane_mask:near
extrn open:near
extrn close:near
extrn read:near
extrn lseek:near
extrn tell:near
extrn g_opt_sprite_dither:byte
extrn g_sintab_param7:byte
extrn g_sintab_param3:byte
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
extrn g_camera:byte
g_view_param_a equ g_camera+000000h        ; state member g_camera.view_param_a (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_x equ g_camera+000008h        ; state member g_camera.ray_x (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_origin_y equ g_camera+00000ch        ; state member g_camera.ray_origin_y (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_y equ g_camera+000010h        ; state member g_camera.ray_y (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_ray_origin_x equ g_camera+000014h        ; state member g_camera.ray_origin_x (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_view_cos equ g_camera+000018h        ; state member g_camera.view_cos (include/c2state.h; tools/refactor/statemap.py keeps the offset)
g_view_sin equ g_camera+00001ch        ; state member g_camera.view_sin (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_world_data:byte
g_shade_table equ g_world_data+0002b0h        ; state member g_world_data.shade_table (include/c2state.h; tools/refactor/statemap.py keeps the offset)
extrn g_sintab_block_a_part:byte
CONST segment dword public use32 'DATA'
s_lx_signature label byte
    db 04ch, 058h, 000h, 000h    ; 00051604  LX..
CONST ends
_DATA segment dword public use32 'DATA'
s_ail_timer_count label byte
    db 000h, 000h    ; 00060270  ..
s_ail_timer_busy label byte
    db 000h, 000h    ; 00060272  ..
s_ail_timer_callbacks label byte
    db 64 dup(0)    ; 00060274
s_ail_timer_callback_sys label byte
    db 000h, 000h, 000h, 000h    ; 000602b4  ....
s_ail_timer_status label byte
    db 32 dup(0)    ; 000602b8
s_ail_timer_status_sys label byte
    db 000h, 000h    ; 000602d8  ..
s_ail_timer_elapsed label byte
    db 68 dup(0)    ; 000602da
s_ail_timer_period label byte
    db 68 dup(0)    ; 0006031e
s_ail_pit_period label byte
    db 000h, 000h, 000h, 000h    ; 00060362  ....
s_ail_old_int8_off label byte
    db 000h, 000h, 000h, 000h    ; 00060366  ....
s_ail_old_int8_sel label byte
    db 000h, 000h, 000h, 000h    ; 0006036a  ....
s_ail_timer_scan label byte
    db 000h, 000h, 000h, 000h    ; 0006036e  ....
s_ail_min_period label byte
    db 000h, 000h, 000h, 000h    ; 00060372  ....
s_ail_pit_reload label byte
    db 000h, 000h, 000h, 000h    ; 00060376  ....
s_ail_drivers label byte
    db 64 dup(0)    ; 0006037a
s_ail_driver_timer label byte
    db 64 dup(0)    ; 000603ba
s_ail_driver_inited label byte
    db 68 dup(0)    ; 000603fa
s_ail_slot_index label byte
    db 000h, 000h, 000h, 000h, 000h, 000h, 000h, 000h    ; 0006043e  ........
s_ail_init_timer label byte
    db 000h, 000h, 000h, 000h    ; 00060446  ....
s_ail_saved_ds label byte
    db 000h, 000h    ; 0006044a  ..
s_ail_driver_limit label byte
    db 0d7h, 000h, 000h, 000h    ; 0006044c  ....
; @fragment CODE2:a45680:3
_DATA ends
_TEXT segment para public use32 'CODE'
assume cs:_TEXT, ds:DGROUP, ss:DGROUP
ifdef OW2_WASM
assume cs:FLAT, ds:FLAT, ss:FLAT, es:FLAT   ; Open Watcom 2 (tools/ow2.py): code labels through DS without a CS: prefix, as WASM 10.0a assembles them under -mf
endif
; @fragment CODE2:a45680:5
public pf_audio_load_driver
public pf_audio_startup
public pf_audio_shutdown
public pf_audio_register_driver
public pf_audio_release_driver
public pf_audio_describe_driver
public pf_audio_detect_device
public pf_audio_init_driver
public pf_audio_play_voc_file
public pf_audio_format_voc_file
public pf_audio_digital_status
public pf_audio_start_digital
public pf_audio_stop_digital
public pf_audio_register_sequence
public pf_audio_release_sequence
public pf_audio_timbre_request
public pf_audio_install_timbre
public pf_audio_start_sequence
public pf_audio_stop_sequence
public pf_audio_resume_sequence
public pf_audio_sequence_status
public pf_audio_sequence_volume
public pf_audio_set_sequence_volume
public pf_audio_set_sequence_tempo
; @fragment CODE2:a45680:7
public _pf_audio_load_driver
public _pf_audio_startup
public _pf_audio_shutdown
public _pf_audio_register_driver
public _pf_audio_describe_driver
public _pf_audio_detect_device
public _pf_audio_init_driver
public _pf_audio_state_table_size
public _pf_audio_timbre_cache_size
public _pf_audio_define_timbre_cache
; @fragment CODE2:a45680:9
L_00045870:
    db 020h
    and byte ptr [eax], al
    db 000h
L_00045874:
    db 020h
    and byte ptr [eax], al
    db 000h
; Page copy helper of pf_audio_load_driver: copies one object page from the image (memcpy when the source is memory,
; otherwise lseek + read).
L_00045878:
    db 056h, 057h
    mov esi, dword ptr [esp + 0xc]
    mov edx, dword ptr [esp + 0x10]
    mov ebx, dword ptr [esp + 0x1c]
    test byte ptr [esp + 0x14], 1
    je short L_000458ab
    mov edi, dword ptr [esp + 0x18]
    mov ecx, ebx
    add esi, edx
    push edi
    mov eax, ecx
    shr ecx, 2
    db 0f2h, 0a5h    ; movsd dword ptr es:[edi], dword ptr [esi] (WASM encodes it differently)
    db 08ah, 0c8h    ; mov cl, al (WASM encodes it differently)
    and cl, 3
    db 0f2h, 0a4h    ; repne movsb (the original's prefix; Open Watcom 2's wasm refuses REPNE on MOVS)
    pop edi
    lea eax, [edx + ebx]
    pop edi
    pop esi
    ret
L_000458ab:
    push 0
    push edx
    push esi
    call lseek
    add esp, 0xc
    push ebx
    push dword ptr [esp + 0x1c]
    push esi
    call read
    add esp, 0xc
    push esi
    call tell
    add esp, 4
    pop edi
    pop esi
    ret
    db 08dh, 040h, 000h    ; lea eax, [eax] (WASM encodes it differently)
; pf_audio_load_driver helper: reads the header of the LX image (from the open file or from memory, flag 1 = memory) and
; returns the number of bytes of memory the loaded image needs.
L_000458d4:
    push esi
    push edi
    push ebp
    sub esp, 0xcc
    mov eax, dword ptr [L_00045870]
    xor edi, edi
    mov dword ptr [esp + 0xc8], eax
    test byte ptr [esp + 0xe0], 1
    je short L_000458fe
    mov ebp, dword ptr [esp + 0xdc]
    jmp short L_00045920
L_000458fe:
    push 0x200
    push dword ptr [esp + 0xe0]
    call open
    add esp, 8
    mov ebp, eax
    cmp eax, -1
    jne short L_00045920
    xor eax, eax
    jmp near ptr L_000459ff
L_00045920:
    push 4
    lea eax, [esp + 0xc8]
    push eax
    push dword ptr [esp + 0xe8]
    push 0x3c
    push ebp
    call L_00045878
    add esp, 0x14
    push 2
    lea eax, [esp + 0xcc]
    push eax
    push dword ptr [esp + 0xe8]
    push dword ptr [esp + 0xd0]
    push ebp
    call L_00045878
    add esp, 0x14
    push offset s_lx_signature
    lea eax, [esp + 0xcc]
    push eax
    call strcmp
    add esp, 8
    test eax, eax
    je short L_0004598b
    push ebp
    call close
    add esp, 4
    xor eax, eax
    add esp, 0xcc
    pop ebp
    pop edi
    pop esi
    ret
L_0004598b:
    push 0xac
    lea eax, [esp + 4]
    push eax
    push dword ptr [esp + 0xe8]
    push dword ptr [esp + 0xd0]
    push ebp
    call L_00045878
    add esp, 0x14
    mov eax, dword ptr [esp + 0xc4]
    xor esi, esi
    add eax, dword ptr [esp + 0x40]
    cmp dword ptr [esp + 0x44], 0
    jbe short L_000459e9
L_000459c0:
    push 0x18
    lea edx, [esp + 0xb0]
    push edx
    push dword ptr [esp + 0xe8]
    push eax
    push ebp
    call L_00045878
    add esp, 0x14
    inc esi
    add edi, dword ptr [esp + 0xac]
    cmp esi, dword ptr [esp + 0x44]
    jb short L_000459c0
L_000459e9:
    test byte ptr [esp + 0xe0], 1
    jne short L_000459fc
    push ebp
    call close
    add esp, 4
L_000459fc:
    lea eax, [edi + 0xf]
L_000459ff:
    add esp, 0xcc
    pop ebp
    pop edi
    pop esi
    ret
    db 08dh, 040h, 000h    ; lea eax, [eax] (WASM encodes it differently)
; pf_audio_load_driver - loads and relocates an LX (OS/2 32-bit executable) image such as the A32*.DLL sound drivers.
; Stack args: name (file name, or the memory image when flag 1 is set), flags (1 = source is memory, 4 = allocate
; the result block), dst (result block when not allocated). Checks the "LX" signature, reads the 0xAC-byte LX header
; and the 0x18-byte object table entries, copies the object pages (read / lseek or memcpy depending on flag 1) and
; applies the internal fixups. Result: base address of the loaded image, or 0. Callers: snd_music_init,
; snd_sfx_init.
pf_audio_load_driver:
_pf_audio_load_driver:
    push esi
    push edi
    push ebp
    sub esp, 0x2d0
    mov ebx, dword ptr [esp + 0x2e0]
    mov eax, dword ptr [L_00045874]
    mov dword ptr [esp + 0x2b4], 0
    mov dword ptr [esp + 0x29c], eax
    test byte ptr [esp + 0x2e4], 1
    je short L_00045a41
    mov edi, ebx
    jmp short L_00045a5d
L_00045a41:
    push 0x200
    push ebx
    call open
    add esp, 8
    mov edi, eax
    cmp eax, -1
    jne short L_00045a5d
    xor eax, eax
    jmp near ptr L_00045f7d
L_00045a5d:
    push dword ptr [esp + 0x2e4]
    push ebx
    call L_000458d4
    add esp, 8
    mov ebx, eax
    test byte ptr [esp + 0x2e4], 4
    je short L_00045aac
    push eax
    call pf_mem_alloc
    add esp, 4
    mov dword ptr [esp + 0x2e8], eax
    test eax, eax
    jne short L_00045aac
    test byte ptr [esp + 0x2e4], 1
    jne short L_00045aa0
    push edi
    call close
    add esp, 4
L_00045aa0:
    xor eax, eax
    add esp, 0x2d0
    pop ebp
    pop edi
    pop esi
    ret
L_00045aac:
    push ebx
    push 0
    push dword ptr [esp + 0x2f0]
    call memset
    add esp, 0xc
    push 4
    lea eax, [esp + 0x290]
    push eax
    push dword ptr [esp + 0x2ec]
    push 0x3c
    push edi
    mov esi, dword ptr [esp + 0x2fc]
    call L_00045878
    add esp, 0x14
    push 2
    lea eax, [esp + 0x2a0]
    push eax
    push dword ptr [esp + 0x2ec]
    push dword ptr [esp + 0x298]
    push edi
    call L_00045878
    add esp, 0x14
    push offset s_lx_signature
    lea eax, [esp + 0x2a0]
    push eax
    call strcmp
    add esp, 8
    test eax, eax
    je short L_00045b3a
    test byte ptr [esp + 0x2e4], 1
    jne short L_00045b2e
    push edi
    call close
    add esp, 4
L_00045b2e:
    xor eax, eax
    add esp, 0x2d0
    pop ebp
    pop edi
    pop esi
    ret
L_00045b3a:
    push 0xac
    lea eax, [esp + 0x194]
    push eax
    push dword ptr [esp + 0x2ec]
    push dword ptr [esp + 0x298]
    push edi
    call L_00045878
    add esp, 0x14
    mov eax, dword ptr [esp + 0x28c]
    mov dword ptr [esp + 0x298], 0
    add eax, dword ptr [esp + 0x1d0]
    cmp dword ptr [esp + 0x1d4], 0
    jbe near ptr L_00045d11
L_00045b85:
    push 0x18
    lea edx, [esp + 0x268]
    push edx
    push dword ptr [esp + 0x2ec]
    push eax
    push edi
    call L_00045878
    add esp, 0x14
    mov dword ptr [esp + 0x2a8], eax
    mov eax, dword ptr [esp + 0x28c]
    mov dword ptr [esp + 0x2b8], 0
    add eax, dword ptr [esp + 0x1d8]
    cmp dword ptr [esp + 0x274], 0
    jbe near ptr L_00045cef
    mov edx, dword ptr [esp + 0x2b4]
    mov ebp, dword ptr [esp + 0x298]
    lea edx, [edx*4]
    lea ebp, [ebp*4]
    mov dword ptr [esp + 0x2b0], edx
L_00045bf1:
    push 8
    lea edx, [esp + 0x280]
    push edx
    push dword ptr [esp + 0x2ec]
    push eax
    push edi
    call L_00045878
    add esp, 0x14
    cmp dword ptr [esp + 0x2b8], 0
    jne short L_00045c46
    test byte ptr [esp + 0x26c], 2
    je short L_00045c3f
    test byte ptr [esp + 0x26c], 1
    je short L_00045c3f
    test si, 0xf
    je short L_00045c3f
    mov edx, esi
    mov ebx, 0x10
    and edx, 0xf
    sub ebx, edx
    add esi, ebx
L_00045c3f:
    mov dword ptr [esp + ebp + 0x240], esi
L_00045c46:
    mov edx, dword ptr [esp + 0x2b0]
    mov dword ptr [esp + 0x2a0], eax
    mov dword ptr [esp + edx], esi
    mov edx, esi
    mov eax, dword ptr [esp + 0x264]
    sub edx, dword ptr [esp + ebp + 0x240]
    sub eax, edx
    inc dword ptr [esp + 0x2b4]
    mov edx, eax
    movzx eax, word ptr [esp + 0x280]
    add dword ptr [esp + 0x2b0], 4
    cmp edx, eax
    jae short L_00045c8f
    mov dword ptr [esp + 0x2a4], edx
    jmp short L_00045c96
L_00045c8f:
    mov dword ptr [esp + 0x2a4], eax
L_00045c96:
    mov cl, byte ptr [esp + 0x1bc]
    push dword ptr [esp + 0x2a4]
    mov eax, dword ptr [esp + 0x280]
    push esi
    shl eax, cl
    push dword ptr [esp + 0x2ec]
    add eax, dword ptr [esp + 0x21c]
    push eax
    push edi
    call L_00045878
    add esp, 0x14
    inc dword ptr [esp + 0x2b8]
    mov eax, dword ptr [esp + 0x2a0]
    mov edx, dword ptr [esp + 0x2b8]
    add esi, dword ptr [esp + 0x2a4]
    cmp edx, dword ptr [esp + 0x274]
    jb near ptr L_00045bf1
L_00045cef:
    inc dword ptr [esp + 0x298]
    mov edx, dword ptr [esp + 0x298]
    mov eax, dword ptr [esp + 0x2a8]
    cmp edx, dword ptr [esp + 0x1d4]
    jb near ptr L_00045b85
L_00045d11:
    push 4
    lea eax, [esp + 0x28c]
    push eax
    mov edx, dword ptr [esp + 0x294]
    push dword ptr [esp + 0x2ec]
    add edx, dword ptr [esp + 0x204]
    push edx
    push edi
    call L_00045878
    add esp, 0x14
    mov edx, eax
    mov dword ptr [esp + 0x294], 0
    cmp dword ptr [esp + 0x1a4], 0
    jbe near ptr L_00045f63
    mov dword ptr [esp + 0x290], 0
L_00045d60:
    push 4
    lea eax, [esp + 0x288]
    push eax
    push dword ptr [esp + 0x2ec]
    push edx
    push edi
    call L_00045878
    add esp, 0x14
    mov edx, eax
    mov eax, dword ptr [esp + 0x288]
    cmp eax, dword ptr [esp + 0x284]
    je near ptr L_00045f32
    mov ebp, dword ptr [esp + 0x290]
    add eax, dword ptr [esp + 0x28c]
    mov dword ptr [esp + 0x2ac], edx
    add eax, dword ptr [esp + 0x1fc]
L_00045dad:
    push 1
    lea edx, [esp + 0x2d0]
    push edx
    push dword ptr [esp + 0x2ec]
    push eax
    push edi
    call L_00045878
    add esp, 0x14
    push 1
    lea edx, [esp + 0x2c8]
    push edx
    push dword ptr [esp + 0x2ec]
    push eax
    push edi
    call L_00045878
    add esp, 0x14
    mov dl, byte ptr [esp + 0x2cc]
    and dl, 7
    movzx edx, dl
    test edx, edx
    jne short L_00045e13
    test byte ptr [esp + 0x2e4], 1
    jne short L_00045e07
    push edi
    call close
    add esp, 4
L_00045e07:
    xor eax, eax
    add esp, 0x2d0
    pop ebp
    pop edi
    pop esi
    ret
L_00045e13:
    mov dl, byte ptr [esp + 0x2c4]
    and dl, 4
    movzx edx, dl
    test edx, edx
    je short L_00045e54
    mov dl, byte ptr [esp + 0x2c4]
    and dl, 0x20
    movzx edx, dl
    test edx, edx
    jne short L_00045e54
    test byte ptr [esp + 0x2e4], 1
    jne short L_00045e48
    push edi
    call close
    add esp, 4
L_00045e48:
    xor eax, eax
    add esp, 0x2d0
    pop ebp
    pop edi
    pop esi
    ret
L_00045e54:
    mov dl, byte ptr [esp + 0x2cc]
    and dl, 0x20
    movzx edx, dl
    test edx, edx
    je short L_00045e84
    test byte ptr [esp + 0x2e4], 1
    jne short L_00045e78
    push edi
    call close
    add esp, 4
L_00045e78:
    xor eax, eax
    add esp, 0x2d0
    pop ebp
    pop edi
    pop esi
    ret
L_00045e84:
    push 2
    lea edx, [esp + 0x2c4]
    push edx
    push dword ptr [esp + 0x2ec]
    push eax
    push edi
    call L_00045878
    add esp, 0x14
    push 1
    lea edx, [esp + 0x2cc]
    push edx
    push dword ptr [esp + 0x2ec]
    push eax
    push edi
    call L_00045878
    add esp, 0x14
    push 2
    lea edx, [esp + 0x2c0]
    push edx
    push dword ptr [esp + 0x2ec]
    push eax
    push edi
    call L_00045878
    add esp, 0x14
    movzx edx, word ptr [esp + 0x2c0]
    cmp edx, dword ptr [esp + 0x1b8]
    ja short L_00045f0e
    movzx ebx, word ptr [esp + 0x2c0]
    movzx esi, byte ptr [esp + 0x2c8]
    mov edx, dword ptr [esp + ebp]
    mov esi, dword ptr [esp + esi*4 + 0x23c]
    add edx, ebx
    movzx ebx, word ptr [esp + 0x2bc]
    add ebx, esi
    mov dword ptr [edx], ebx
L_00045f0e:
    mov edx, dword ptr [esp + 0x284]
    add edx, dword ptr [esp + 0x28c]
    add edx, dword ptr [esp + 0x1fc]
    cmp eax, edx
    jb near ptr L_00045dad
    mov edx, dword ptr [esp + 0x2ac]
L_00045f32:
    mov eax, dword ptr [esp + 0x284]
    inc dword ptr [esp + 0x294]
    mov dword ptr [esp + 0x288], eax
    mov eax, dword ptr [esp + 0x294]
    add dword ptr [esp + 0x290], 4
    cmp eax, dword ptr [esp + 0x1a4]
    jb near ptr L_00045d60
L_00045f63:
    test byte ptr [esp + 0x2e4], 1
    jne short L_00045f76
    push edi
    call close
    add esp, 4
L_00045f76:
    mov eax, dword ptr [esp + 0x2e8]
L_00045f7d:
    add esp, 0x2d0
    pop ebp
    pop edi
    pop esi
    ret
    db 000h
; AIL helper (register call): finds the entry address of a driver function. In: ebx = driver handle (0..15), eax =
; function number. Walks the function table of the driver image (8-byte entries: function number, address; ended by
; -1) and returns the address in eax, or 0 when the handle is invalid or the function does not exist.
L_00045f88:
    db 083h, 0fbh, 010h, 073h, 01dh
    shl ebx, 1
    shl ebx, 1
    mov ebx, dword ptr [ebx + s_ail_drivers]
    cmp ebx, 0
    je short L_00045faa
L_00045f9c:
    mov ecx, dword ptr [ebx]
    db 03bh, 0c8h    ; cmp ecx, eax (WASM encodes it differently)
    je short L_00045fb0
    add ebx, 8
    cmp ecx, -1
    jne short L_00045f9c
L_00045faa:
    mov eax, 0
    ret
L_00045fb0:
    mov eax, dword ptr [ebx + 4]
    ret
; AIL helper: calls a driver function. The function number is in eax, the driver handle is the first stack argument
; (the caller's arguments stay on the stack, so the driver function sees them as its own); it looks the function up
; (above) and JUMPS to it, or just returns 0 when the driver does not provide it. All ail_* entries below are two-
; instruction stubs "mov eax, <function number> / jmp dispatch"; the numbers are those of the Miles Audio Interface
; Library 2.x driver interface.
L_00045fb4:
    db 08bh, 0dch    ; mov ebx, esp (WASM encodes it differently)
    mov ebx, dword ptr [ebx + 4]
    call L_00045f88
    cmp eax, 0
    je short L_00045fc5
    jmp eax
L_00045fc5:
    ret
; AIL timer interrupt service routine (installed on INT 8 by the install helper below): saves all registers, loads
; DS/ES from the saved DS, guards against re-entry (s_ail_timer_busy), then walks the 17 timer slots: for every
; running timer it adds the PIT period to the elapsed counter and, when the timer period has passed, subtracts it
; and calls the timer callback (the re-entry guard is released first for the system slot). Ends with the EOI to the
; interrupt controller (out 20h) and iretd.
L_00045fc6:
    pushad
    push ds
    push es
    push fs
    push gs
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    cld
    mov ds, word ptr cs:[s_ail_saved_ds]
    mov es, word ptr cs:[s_ail_saved_ds]
    cmp word ptr [s_ail_timer_busy], 0
    je short L_00045fec
    jmp short L_0004606b
L_00045fec:
    mov word ptr [s_ail_timer_busy], 1
    mov dword ptr [s_ail_timer_scan], 0
L_00045fff:
    mov esi, dword ptr [s_ail_timer_scan]
    shl esi, 1
    cmp word ptr [esi + s_ail_timer_status], 2
    jne short L_00046053
    shl esi, 1
    mov eax, dword ptr [esi + s_ail_timer_elapsed]
    add eax, dword ptr [s_ail_pit_period]
    cmp eax, dword ptr [esi + s_ail_timer_period]
    jae short L_0004602f
    mov dword ptr [esi + s_ail_timer_elapsed], eax
    jmp short L_00046053
L_0004602f:
    sub eax, dword ptr [esi + s_ail_timer_period]
    mov dword ptr [esi + s_ail_timer_elapsed], eax
    cmp dword ptr [s_ail_timer_scan], 0x10
    jb short L_0004604d
    mov word ptr [s_ail_timer_busy], 0
L_0004604d:
    call dword ptr [esi + s_ail_timer_callbacks]
L_00046053:
    inc dword ptr [s_ail_timer_scan]
    cmp dword ptr [s_ail_timer_scan], 0x10
    jbe short L_00045fff
    mov word ptr [s_ail_timer_busy], 0
L_0004606b:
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
L_0004607b:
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
L_0004609b:
    push esi
    push edi
    push es
    pushfd
    cli
    push ds
    pop es
    cld
    mov dword ptr [s_ail_pit_period], 0xffffffff
    mov edi, offset s_ail_timer_status
    mov ecx, 0x11
    mov eax, 0
    rep stosw
    mov edi, offset s_ail_timer_elapsed
    mov ecx, 0x11
    rep stosd
    mov edi, offset s_ail_timer_period
    mov ecx, 0x11
    rep stosd
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_000460e2
    sti
L_000460e2:
    pop ebp
    popfd
    pop es
    pop edi
    pop esi
    ret
; AIL helper: installs the timer interrupt. Saves the old INT 8 vector (DOS function 35h) in s_ail_old_int8_off/sel,
; sets the system timer callback and installs the AIL interrupt service routine on INT 8 (DOS function 25h).
L_000460e8:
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
    mov ebx, offset L_0004607b
    mov dword ptr [s_ail_timer_callback_sys], ebx
    mov eax, 8
    mov edx, offset L_00045fc6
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
    je short L_00046132
    sti
L_00046132:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; AIL helper: removes the timer interrupt: puts the saved original INT 8 vector back (DOS function 25h).
L_00046137:
    push esi
    push edi
    pushfd
    cli
    mov dword ptr [s_ail_timer_scan], 0xffffffff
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
    je short L_0004616a
    sti
L_0004616a:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; AIL helper (stack arg: reload value): programs PIT channel 0 (command 36h on port 43h: mode 3, 16-bit) with the
; given reload value (low byte, then high byte on port 40h) and remembers it in s_ail_pit_reload. Interrupts are
; disabled during the sequence.
L_0004616f:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov al, 0x36
    out 0x43, al
    mov eax, dword ptr [ebp + 8]
    mov dword ptr [s_ail_pit_reload], eax
    jmp short L_00046184
L_00046184:
    out 0x40, al
    db 08ah, 0c4h    ; mov al, ah (WASM encodes it differently)
    jmp short L_0004618a
L_0004618a:
    out 0x40, al
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_00046197
    sti
L_00046197:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (stack arg: period value): converts a period given in the AIL timer units to a PIT reload value (value
; * 10000 / 8380 for values below 0xD68D, else 0 = the full 65536 count) and programs it through the helper above.
L_0004619d:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    mov eax, 0
    cmp dword ptr [ebp + 8], 0xd68d
    jae short L_000461c1
    mov eax, dword ptr [ebp + 8]
    mov ebx, 0x20bc
    mov ecx, 0x2710
    mul ecx
    div ebx
L_000461c1:
    push eax
    call L_0004616f
    add esp, 4
    pop edi
    pop esi
    leave
    ret
; AIL helper: recomputes the base timer rate. Finds the smallest period of all running timers, and when it differs
; from the current PIT period, reprograms the PIT and clears the elapsed counters.
L_000461ce:
    push esi
    push edi
    push es
    pushfd
    cli
    cld
    mov dword ptr [s_ail_min_period], 0xffffffff
    mov esi, 0
L_000461e3:
    db 08bh, 0deh    ; mov ebx, esi (WASM encodes it differently)
    shl ebx, 1
    cmp word ptr [ebx + s_ail_timer_status], 0
    je short L_00046205
    mov eax, dword ptr [ebx*2 + s_ail_timer_period]
    cmp eax, dword ptr [s_ail_min_period]
    jae short L_00046205
    mov dword ptr [s_ail_min_period], eax
L_00046205:
    inc esi
    cmp esi, 0x10
    jbe short L_000461e3
    mov eax, dword ptr [s_ail_min_period]
    cmp eax, dword ptr [s_ail_pit_period]
    je short L_00046243
    mov dword ptr [s_ail_timer_scan], 0xffffffff
    mov dword ptr [s_ail_pit_period], eax
    push eax
    call L_0004619d
    add esp, 4
    mov edi, offset s_ail_timer_elapsed
    mov ecx, 0x11
    mov eax, 0
    push ds
    pop es
    rep stosd
L_00046243:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0004624e
    sti
L_0004624e:
    pop ebp
    popfd
    pop es
    pop edi
    pop esi
    ret
; pf_audio_startup - initialises the AIL run-time. Saves DS (the timer ISR needs it), clears the timer count, the driver
; table and the per-driver tables (timer handles set to -1, init flags cleared). Callers: snd_music_init,
; snd_sfx_init.
pf_audio_startup:
_pf_audio_startup:
    push esi
    push edi
    push es
    pushfd
    cli
    mov word ptr [s_ail_saved_ds], ds
    mov es, word ptr [s_ail_saved_ds]
    mov word ptr [s_ail_timer_count], 0
    mov word ptr [s_ail_timer_busy], 0
    cld
    mov edi, offset s_ail_drivers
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
    je short L_000462b8
    sti
L_000462b8:
    pop ebp
    popfd
    pop es
    pop edi
    pop esi
    ret
; pf_audio_shutdown - shuts the AIL run-time down: for every registered driver releases its timer and calls the driver
; shutdown function (0x68), then releases all timers (restores INT 8 and the PIT). Callers: snd_music_init /
; snd_sfx_init (error paths), sys_shutdown_devices, pf_mouse_reset.
pf_audio_shutdown:
_pf_audio_shutdown:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov dword ptr [s_ail_slot_index], 0
L_000462cf:
    mov esi, dword ptr [s_ail_slot_index]
    shl esi, 2
    mov edx, dword ptr [esi + s_ail_driver_timer]
    mov eax, dword ptr [esi + s_ail_drivers]
    cmp eax, 0
    je short L_00046308
    cmp edx, -1
    je short L_000462f7
    push edx
    call L_000463dd
    add esp, 4
L_000462f7:
    push dword ptr [ebp + 8]
    push dword ptr [s_ail_slot_index]
    call L_0004678a
    add esp, 8
L_00046308:
    inc dword ptr [s_ail_slot_index]
    cmp dword ptr [s_ail_slot_index], 0x10
    jne short L_000462cf
    call L_0004642a
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_00046327
    sti
L_00046327:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (timer service): registers a timer. Stack arg: callback pointer. Returns the handle 0..15 of the first
; free slot (status 0) or -1 when all are used. The first timer registered resets the tables, installs the INT 8
; handler and starts the system timer slot with the default period 0xD68D.
L_0004632d:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, 0
L_00046339:
    cmp word ptr [ebx + s_ail_timer_status], 0
    je short L_00046352
    add ebx, 2
    cmp ebx, 0x20
    jb short L_00046339
    mov eax, 0xffffffff
    jmp short L_000463cc
L_00046352:
    db 08bh, 0c3h    ; mov eax, ebx (WASM encodes it differently)
    shr eax, 1
    mov word ptr [ebx + s_ail_timer_status], 1
    mov esi, dword ptr [ebp + 8]
    shl ebx, 1
    mov dword ptr [ebx + s_ail_timer_callbacks], esi
    mov dword ptr [ebx + s_ail_timer_period], 0xffffffff
    inc word ptr [s_ail_timer_count]
    cmp word ptr [s_ail_timer_count], 1
    jne short L_000463cc
    push eax
    call L_0004609b
    mov word ptr [s_ail_timer_status_sys], 1
    call L_000460e8
    push 0xd68d
    push 0x10
    call L_000464f9
    add esp, 8
    push 0x10
    call L_0004644f
    add esp, 4
    pop eax
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    shl ebx, 1
    mov word ptr [ebx + s_ail_timer_status], 1
    shl ebx, 1
    mov dword ptr [ebx + s_ail_timer_period], 0xffffffff
L_000463cc:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_000463d7
    sti
L_000463d7:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (timer service): releases a timer handle (stack arg). Clears its status, decrements the timer count
; and, when the last timer is gone, restores the PIT to the default rate and uninstalls the INT 8 handler.
L_000463dd:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    cmp ebx, -1
    je short L_00046419
    shl ebx, 1
    cmp word ptr [ebx + s_ail_timer_status], 0
    je short L_00046419
    mov word ptr [ebx + s_ail_timer_status], 0
    dec word ptr [s_ail_timer_count]
    jne short L_00046419
    push 0
    call L_0004616f
    add esp, 4
    call L_00046137
L_00046419:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_00046424
    sti
L_00046424:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (timer service): releases all 16 timers (handles 15 down to 0).
L_0004642a:
    push esi
    push edi
    pushfd
    cli
    mov esi, 0xf
L_00046433:
    push esi
    call L_000463dd
    add esp, 4
    dec esi
    jge short L_00046433
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0004644a
    sti
L_0004644a:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; AIL helper (timer service): starts a timer: status 1 (allocated) becomes 2 (running). Stack arg: handle. An
; unnamed variant that follows starts all timers (handles 15 down to 0).
L_0004644f:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    cmp word ptr [ebx + s_ail_timer_status], 1
    jne short L_0004646e
    mov word ptr [ebx + s_ail_timer_status], 2
L_0004646e:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_00046479
    sti
L_00046479:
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
L_00046488:
    push esi
    call L_0004644f
    add esp, 4
    dec esi
    jge short L_00046488
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0004649f
    sti
L_0004649f:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
L_000464a4:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    cmp word ptr [ebx + s_ail_timer_status], 2
    jne short L_000464c3
    mov word ptr [ebx + s_ail_timer_status], 1
L_000464c3:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_000464ce
    sti
L_000464ce:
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
L_000464dd:
    push esi
    call L_000464a4
    add esp, 4
    dec esi
    jge short L_000464dd
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_000464f4
    sti
L_000464f4:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; AIL helper (timer service): sets the period of a timer. Stack args: handle, period (PIT units). Stores the period,
; clears the elapsed counter and recomputes the base rate. The status of the timer is preserved.
L_000464f9:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    movzx eax, word ptr [ebx + s_ail_timer_status]
    push eax
    mov word ptr [ebx + s_ail_timer_status], 1
    shl ebx, 1
    mov eax, dword ptr [ebp + 0xc]
    mov dword ptr [ebx + s_ail_timer_period], eax
    mov dword ptr [ebx + s_ail_timer_elapsed], 0
    call L_000461ce
    pop eax
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    mov word ptr [ebx + s_ail_timer_status], ax
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_00046548
    sti
L_00046548:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper (timer service): sets the rate of a timer in Hz. Stack args: handle, frequency. Period = 1000000 /
; frequency, passed to the period routine above.
L_0004654e:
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
    call L_000464f9
    add esp, 8
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_0004657b
    sti
L_0004657b:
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
    jne short L_00046595
    mov eax, 0xd68d
    jmp short L_000465a9
L_00046595:
    mov eax, 0x2710
    mov edx, 0
    mov ebx, 0x2e9c
    mul dword ptr [ebp + 0xc]
    div ebx
L_000465a9:
    push eax
    push dword ptr [ebp + 8]
    call L_000464f9
    add esp, 8
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_000465c0
    sti
L_000465c0:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
L_000465c6:
    push esi
    push edi
    pushfd
    cli
    mov eax, dword ptr [s_ail_pit_reload]
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_000465da
    sti
L_000465da:
    pop ebp
    popfd
    pop edi
    pop esi
    ret
; pf_audio_register_driver - registers a loaded driver image in the first free of 16 slots. The image must carry the
; "Copy" signature at +4 and a version not above s_ail_driver_limit; its function table is queried. Stack arg:
; driver image. Result: handle 0..15, or -1. Callers: snd_music_init, snd_sfx_init.
pf_audio_register_driver:
_pf_audio_register_driver:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov dword ptr [s_ail_slot_index], 0
L_000465f0:
    mov esi, dword ptr [s_ail_slot_index]
    shl esi, 1
    shl esi, 1
    mov eax, dword ptr [esi + s_ail_drivers]
    cmp eax, 0
    je short L_0004661b
    inc dword ptr [s_ail_slot_index]
    cmp dword ptr [s_ail_slot_index], 0x10
    jne short L_000465f0
    mov eax, 0xffffffff
    jmp short L_0004665d
L_0004661b:
    mov edi, dword ptr [ebp + 8]
    mov eax, 0xffffffff
    cmp dword ptr [edi + 4], 0x79706f43
    jne short L_0004665d
    mov edi, dword ptr [edi]
    mov dword ptr [esi + s_ail_drivers], edi
    push dword ptr [s_ail_slot_index]
    call L_0004669c
    add esp, 4
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    cmp eax, 0
    mov eax, 0xffffffff
    je short L_0004665d
    mov edx, dword ptr [edi]
    cmp edx, dword ptr [s_ail_driver_limit]
    ja short L_0004665d
    mov eax, dword ptr [s_ail_slot_index]
L_0004665d:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_00046668
    sti
L_00046668:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; pf_audio_release_driver - frees a driver slot (handle < 16) by clearing its table entry. Callers:
; snd_music_shutdown, snd_sfx_shutdown.
pf_audio_release_driver:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    mov ebx, dword ptr [ebp + 8]
    cmp ebx, 0x10
    jae short L_0004668b
    shl ebx, 1
    shl ebx, 1
    mov dword ptr [ebx + s_ail_drivers], 0
L_0004668b:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_00046696
    sti
L_00046696:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; pf_audio_describe_driver - returns a pointer to the driver information record (driver function 0x64, with a callback
; that returns the PIT reload value); word 1 of the record is the driver type, 2 = digital sound. Stack arg: handle.
; Callers: snd_music_init, snd_sfx_init.
L_0004669c:
pf_audio_describe_driver:
_pf_audio_describe_driver:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    mov eax, offset L_000465c6
    push eax
    push dword ptr [ebp + 8]
    mov eax, 0x64
    call L_00045fb4
    add esp, 8
    pop edi
    pop esi
    leave
    ret
; pf_audio_detect_device - driver function 0x65: asks the driver to detect the sound hardware at the given I/O port, IRQ
; and DMA values. Stack args: handle and four hardware values (I/O port, IRQ, DMA and one more). Result: non-zero
; when found.
pf_audio_detect_device:
_pf_audio_detect_device:
    mov eax, 0x65
    jmp near ptr L_00045fb4
; pf_audio_init_driver - initialises the driver (function 0x66) with I/O address, IRQ, DMA values. When the driver asks
; for a service timer (info record +0x20 = rate, and function 0x67 present) a timer is registered, set to that rate
; and started after the init call. Stack args: handle and the same four hardware values as pf_audio_detect_device.
pf_audio_init_driver:
_pf_audio_init_driver:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    push esi
    push edi
    pushfd
    cli
    cmp dword ptr [ebp + 8], 0x10
    jae near ptr L_00046779
    mov dword ptr [s_ail_init_timer], 0xffffffff
    push dword ptr [ebp + 8]
    call L_0004669c
    add esp, 4
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    mov esi, dword ptr [edi + 0x20]
    cmp esi, -1
    je short L_00046735
    mov eax, 0x67
    mov ebx, dword ptr [ebp + 8]
    call L_00045f88
    db 08bh, 0d8h    ; mov ebx, eax (WASM encodes it differently)
    cmp ebx, 0
    je short L_00046735
    db 08bh, 0f8h    ; mov edi, eax (WASM encodes it differently)
    push edi
    call L_0004632d
    add esp, 4
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    shl ebx, 1
    mov dword ptr [ebx + s_ail_driver_timer], eax
    mov dword ptr [s_ail_init_timer], eax
    push esi
    push dword ptr [s_ail_init_timer]
    call L_0004654e
    add esp, 8
L_00046735:
    push dword ptr [ebp + 0x18]
    push dword ptr [ebp + 0x14]
    push dword ptr [ebp + 0x10]
    push dword ptr [ebp + 0xc]
    push dword ptr [ebp + 8]
    mov eax, 0x66
    call L_00045fb4
    add esp, 0x14
    mov ebx, dword ptr [ebp + 8]
    shl ebx, 1
    shl ebx, 1
    mov dword ptr [ebx + s_ail_driver_inited], 1
    cmp dword ptr [s_ail_init_timer], -1
    je short L_00046779
    push dword ptr [s_ail_init_timer]
    call L_0004644f
    add esp, 4
L_00046779:
    push ebp
    db 08bh, 0ech    ; mov ebp, esp (WASM encodes it differently)
    test byte ptr [ebp + 5], 2
    cli
    je short L_00046784
    sti
L_00046784:
    pop ebp
    popfd
    pop edi
    pop esi
    leave
    ret
; AIL helper: shuts one driver down. Stack arg: driver handle. If the driver was initialised, releases its service
; timer (when it had one) and calls driver function 0x68 (shutdown).
L_0004678a:
    db 08bh, 0dch    ; mov ebx, esp (WASM encodes it differently)
    mov ebx, dword ptr [ebx + 4]
    cmp ebx, 0x10
    jae short L_000467c6
    shl ebx, 1
    shl ebx, 1
    mov edx, 0
    xchg dword ptr [ebx + s_ail_driver_inited], edx
    cmp edx, 0
    je short L_000467c6
    mov edx, dword ptr [ebx + s_ail_driver_timer]
    cmp edx, -1
    je short L_000467bc
    push edx
    call L_000463dd
    add esp, 4
L_000467bc:
    mov eax, 0x68
    jmp near ptr L_00045fb4
L_000467c6:
    ret
    mov eax, 0x78
    jmp near ptr L_00045fb4
    mov eax, 0x79
    jmp near ptr L_00045fb4
    mov eax, 0x86
    jmp near ptr L_00045fb4
    mov eax, 0x7a
    jmp near ptr L_00045fb4
; pf_audio_play_voc_file - digital driver function 0x7b: hands the prepared sample buffer to the driver (driver,
; buffer, size, -1) before playback starts. Caller: snd_sfx_play.
pf_audio_play_voc_file:
    mov eax, 0x7b
    jmp near ptr L_00045fb4
; pf_audio_format_voc_file - digital driver function 0x85: prepares a VOC sound (driver, VOC data, block -1 = from the
; first block) for playback. Caller: snd_sfx_play.
pf_audio_format_voc_file:
    mov eax, 0x85
    jmp near ptr L_00045fb4
; pf_audio_digital_status - digital driver function 0x7c: playback status; the game treats 2 as "playing".
; Callers: snd_sfx_is_playing, snd_sfx_stop, snd_sfx_set_enabled.
pf_audio_digital_status:
    mov eax, 0x7c
    jmp near ptr L_00045fb4
; pf_audio_start_digital - digital driver function 0x7d: starts playback of the prepared sample. Caller:
; snd_sfx_play.
pf_audio_start_digital:
    mov eax, 0x7d
    jmp near ptr L_00045fb4
; pf_audio_stop_digital - digital driver function 0x7e: stops the sample that is playing. Callers: snd_sfx_stop,
; snd_sfx_set_enabled.
pf_audio_stop_digital:
    mov eax, 0x7e
    jmp near ptr L_00045fb4
    mov eax, 0x7f
    jmp near ptr L_00045fb4
    mov eax, 0x80
    jmp near ptr L_00045fb4
    mov eax, 0x81
    jmp near ptr L_00045fb4
    mov eax, 0x82
    jmp near ptr L_00045fb4
    mov eax, 0x83
    jmp near ptr L_00045fb4
    mov eax, 0x84
    jmp near ptr L_00045fb4
; pf_audio_state_table_size - music driver function 0x96: size in bytes of the state table of one sequence. Caller:
; snd_music_init.
_pf_audio_state_table_size:
    mov eax, 0x96
    jmp near ptr L_00045fb4
; pf_audio_register_sequence - music driver function 0x97: creates a sequence from XMIDI data. Stack args: driver, state
; area, sequence number, XMIDI data, 0. Result: sequence handle or -1. Caller: snd_music_load_song.
pf_audio_register_sequence:
    mov eax, 0x97
    jmp near ptr L_00045fb4
; pf_audio_release_sequence - music driver function 0x98: frees a sequence handle. Callers:
; snd_music_release_song, snd_music_release_all.
pf_audio_release_sequence:
    mov eax, 0x98
    jmp near ptr L_00045fb4
; pf_audio_timbre_cache_size - music driver function 0x99: size of the timbre (instrument) cache the driver
; wants. Caller: snd_music_init.
_pf_audio_timbre_cache_size:
    mov eax, 0x99
    jmp near ptr L_00045fb4
; pf_audio_define_timbre_cache - music driver function 0x9a: gives the driver its timbre cache buffer. Caller:
; snd_music_init.
_pf_audio_define_timbre_cache:
    mov eax, 0x9a
    jmp near ptr L_00045fb4
; pf_audio_timbre_request - music driver function 0x9b: returns the next instrument (bank << 8 | patch) that the sequence
; still needs, or 0xFFFF when none. Caller: snd_music_load_song.
pf_audio_timbre_request:
    mov eax, 0x9b
    jmp near ptr L_00045fb4
; pf_audio_install_timbre - music driver function 0x9c: installs an instrument. Stack args: driver, bank, patch, data
; pointer (found in the SAMPLE.AD directory). Caller: snd_music_load_song.
pf_audio_install_timbre:
    mov eax, 0x9c
    jmp near ptr L_00045fb4
    mov eax, 0x9d
    jmp near ptr L_00045fb4
    mov eax, 0x9e
    jmp near ptr L_00045fb4
    mov eax, 0x9f
    jmp near ptr L_00045fb4
; pf_audio_start_sequence - music driver function 0xaa: starts a sequence (driver, handle). Callers: snd_music_start,
; snd_music_start_fade_in, snd_music_stop.
pf_audio_start_sequence:
    mov eax, 0xaa
    jmp near ptr L_00045fb4
; pf_audio_stop_sequence - music driver function 0xab: stops a sequence (driver, handle). Caller: snd_music_stop.
pf_audio_stop_sequence:
    mov eax, 0xab
    jmp near ptr L_00045fb4
; pf_audio_resume_sequence - music driver function 0xad: resumes a stopped sequence that is already loaded (driver,
; handle). Caller: snd_music_switch.
pf_audio_resume_sequence:
    mov eax, 0xad
    jmp near ptr L_00045fb4
; pf_audio_sequence_status - music driver function 0xae: status of a sequence (driver, handle); 0 or 2 mean not playing
; (free / done).
pf_audio_sequence_status:
    mov eax, 0xae
    jmp near ptr L_00045fb4
; pf_audio_sequence_volume - music driver function 0xaf: current volume of the sequence (driver, handle); 0 when a fade-
; out has finished.
pf_audio_sequence_volume:
    mov eax, 0xaf
    jmp near ptr L_00045fb4
    mov eax, 0xb0
    jmp near ptr L_00045fb4
; pf_audio_set_sequence_volume - music driver function 0xb1: sets the sequence volume. Stack args: driver, handle,
; volume, fade time in ms.
pf_audio_set_sequence_volume:
    mov eax, 0xb1
    jmp near ptr L_00045fb4
; pf_audio_set_sequence_tempo - music driver function 0xb2: sets the playback tempo in percent. Stack args: driver,
; handle, tempo, time in ms.
pf_audio_set_sequence_tempo:
    mov eax, 0xb2
    jmp near ptr L_00045fb4
    mov eax, 0xb3
    jmp near ptr L_00045fb4
    mov eax, 0xb4
    jmp near ptr L_00045fb4
    mov eax, 0xb5
    jmp near ptr L_00045fb4
    mov eax, 0xb6
    jmp near ptr L_00045fb4
    mov eax, 0xb7
    jmp near ptr L_00045fb4
    mov eax, 0xb9
    jmp near ptr L_00045fb4
    mov eax, 0xba
    jmp near ptr L_00045fb4
    mov eax, 0xbb
    jmp near ptr L_00045fb4
    mov eax, 0xbc
    jmp near ptr L_00045fb4
    mov eax, 0xbd
    jmp near ptr L_00045fb4
    mov eax, 0xbe
    jmp near ptr L_00045fb4
    mov eax, 0xbf
    jmp near ptr L_00045fb4
    mov eax, 0xc0
    jmp near ptr L_00045fb4
    mov eax, 0xc1
    jmp near ptr L_00045fb4
    mov eax, 0xc2
    jmp near ptr L_00045fb4
; @fragment CODE2:a45680:11
_TEXT ends
end
