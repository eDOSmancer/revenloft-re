/* colscale.h: the C column scaler of the CODE.2 C references (docs/REFACTOR.md 4.7; phase 4 lane 4.C1), included by
   src/engine/view/raycast.c and src/engine/view/sprscale.c only (IMPL=c and the host build).
   The wall and sprite column scalers of the SINTAB file are x86 code held as data: sintab_load reads one per tile
   size, 0x204 bytes behind a header of two word tables (offset of the code of line k, k = 0 .. 128; rows of line k),
   and the assembler of view_draw_walls / view_draw_scaled_sprite calls into that code (call eax: esi = source column,
   edi = screen address, ecx = shade word), after patching a ret (0xc3) over the first byte of the line where the
   column ends and a jmp short (0xeb) over the first word of lines to be skipped.  The C does not execute the code: it
   reads the code as the list of byte loads and stores it is and does what each one does, so every patch keeps its
   effect.  The forms are those of the game's file (every one of its 127 tiles: per drawn line mov al, [esi + d32] /
   mov ah, al / sub eax, ecx, then one mov [edi + d32], al or ah per screen row, the shaded byte alternating; line 128 a
   ret) and those of the unit tests' synthetic tiles (mov al, [esi + d8] / sub al, cl / mov [edi + d32], al ... /
   xchg cl, ch).  Only the low word of eax and ecx is followed: no form stores or uses another byte; eax starts as the
   code address, as the call leaves it.  A form outside the list ends the call (the game's code has none; the
   assembler would execute whatever it is).  The changed ecx (xchg) is not given back: both assembler callers keep
   ecx across the call. */
#ifndef _COLSCALE_H
#define _COLSCALE_H
#include "vram.h"

static void column_scale(unsigned char *code, unsigned long shade, unsigned char *src, volatile unsigned char *dst)
{
    unsigned char *pc = code, al = (unsigned char)(unsigned long)code, ah = (unsigned char)((unsigned long)code >> 8);
    unsigned char cl = (unsigned char)shade, ch = (unsigned char)(shade >> 8), t;
    unsigned ax;
    for (;;) {
        switch (pc[0]) {
        case 0xc3:                                          /* ret */
            return;
        case 0xeb:                                          /* jmp short */
            pc += 2 + (signed char)pc[1];
            break;
        case 0x8a:                                          /* mov al, [esi + d32] / [esi + d8] */
            if (pc[1] == 0x86) { al = src[*(int *)(pc + 2)]; pc += 6; break; }
            if (pc[1] == 0x46) { al = src[(signed char)pc[2]]; pc += 3; break; }
            return;
        case 0x88:                                          /* mov ah, al / mov [edi + d32], al / ah */
            if (pc[1] == 0xc4) { ah = al; pc += 2; break; }
            if (pc[1] == 0x87) { VWR8(dst + *(int *)(pc + 2), al); pc += 6; break; }
            if (pc[1] == 0xa7) { VWR8(dst + *(int *)(pc + 2), ah); pc += 6; break; }
            return;
        case 0x29:                                          /* sub eax, ecx: the low word with the borrow into ah */
            if (pc[1] != 0xc8) return;
            ax = ((unsigned)ah << 8 | al) - ((unsigned)ch << 8 | cl);
            al = (unsigned char)ax; ah = (unsigned char)(ax >> 8);
            pc += 2;
            break;
        case 0x2a:                                          /* sub al, cl */
            if (pc[1] != 0xc1) return;
            al = (unsigned char)(al - cl);
            pc += 2;
            break;
        case 0x86:                                          /* xchg cl, ch */
            if (pc[1] != 0xe9) return;
            t = cl; cl = ch; ch = t;
            pc += 2;
            break;
        default:
            return;
        }
    }
}

#endif
