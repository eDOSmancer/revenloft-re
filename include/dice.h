#ifndef _DICE_H
#define _DICE_H
extern int dice_roll(int n, int sides, int add, int bonus);   /* dice roll; clobbers EBX */
#pragma aux dice_roll modify [eax ebx ecx edx];
#endif
