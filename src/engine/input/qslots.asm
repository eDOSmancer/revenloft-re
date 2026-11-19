; @modular CODE1 CODE2
; qslots.asm - the two bytes of the input event queue (src/engine/input/queue.c, docs/REFACTOR.md 6.4 step 3.2b).
; STANDIN: they are placed in the code segment (written through DS like the code this program patches elsewhere, which
; DOS/4GW allows).  As uninitialised C data they would follow the C library's _BSS, and that class ends on a paragraph
; boundary right behind the library's last object: one byte more moves the stack and the heap by 16 bytes, and with the
; heap every pointer the game keeps in the resource blocks that the integration tests checksum.  Back to static data in
; queue.c when that layout no longer has to be kept.
.386p
_TEXT segment dword public use32 'CODE'
public input_q_flags, input_q_move
input_q_flags   db 0            ; pending requests: 1 quit, 2 Space, 4 the hot key (CODE.1 Esc, CODE.2 P)
input_q_move    db 0            ; CODE.2: pending movement intent, 1 + kind * 2 + (sense > 0); 0 = none
                db 2 dup (0)
_TEXT ends
end
