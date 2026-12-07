/* pf_dos.h - record types of the DOS backend's own data (src/platform/dos), both programs (lane 4.T4).  Types only:
   the objects are declared by the backend files (a declaration in a header both programs share needs the same
   original name in both, and one more declaration in c1pf.h changes the code of CODE.1 pf_audio_load_driver). */
#ifndef PF_DOS_H
#define PF_DOS_H
/* the DPMI real-mode register block of function 0300h (0x32 bytes): pf_rm_int33 calls int 33h through it (mouse.c:
   the SWIFT query of the mouse driver; g_dpmi_rm_regs) */
#pragma pack(1)
struct dpmi_rm_regs { int edi, esi, ebp, reserved, ebx, edx, ecx, eax; short flags, es, ds, fs, gs, ip, cs, sp, ss; };
#pragma pack()
#endif
