/* The DOS backend's own declarations (lane 4.X1): the interrupt handlers, the saved vectors and the real-mode mouse
   callback stub - symbols with DOS types (__interrupt, __far) that only the backends name.  Included by the files
   of src/platform/dos and src/platform/fake; nothing above the platform interface includes it
   (tools/refactor/phase4work.py scope_check). */
#ifndef _C2PFDOS_H
#define _C2PFDOS_H
extern void __interrupt __far pf_irq_divide_handler(void);
extern void __interrupt __far pf_irq_keyboard_handler(void);
extern void __interrupt __far pf_irq_timer_handler(void);
extern void __far pf_mouse_callback_stub();
extern int __far pf_critical_error_handler(unsigned,unsigned,unsigned __far*);
extern void(__interrupt __far*g_irq_old_div)();
extern void(__interrupt __far*g_irq_old_kbd)();
extern void(__interrupt __far*g_irq_old_timer)();
#endif
