; Test launcher for whole-program runs (docs/REFACTOR.md, section 5.6), in place of the game's own launcher R.EXE.
;   LAUNCH PROGRAM [T]
; CODE.1 and CODE.2 take one argument: the linear address, in decimal, of a 256-byte configuration block that the
; launcher owns.  This 16-bit .COM program keeps such a block - its bytes from the file LAUNCH.BLK in the current
; directory if there is one, else all zero (byte 0x64 = 0 makes the program read SOUND.CFG itself) - starts PROGRAM
; with the block's address as argument, writes the block back to LAUNCH.OUT afterwards (what the program left in it:
; the hand-over between CODE.1 and CODE.2 goes through it) and prints the program's exit code as "exit=XX" (hex).
; T: pin the BIOS tick count - 0040:006C is set to 0 and IRQ0 is masked at the interrupt controller while the
; program runs, so that every read of the BIOS tick (the start-up seed of both programs reads it inline) sees the
; same value; the mask is restored afterwards.
;   wasm launch.asm;  wlink format dos com name launch file launch
_TEXT segment word public use16 'CODE'
assume cs:_TEXT, ds:_TEXT, es:_TEXT, ss:_TEXT
org 100h
start:
    mov sp, offset stacktop
    mov bx, offset endprog + 15         ; give the memory behind this program back to DOS
    mov cl, 4
    shr bx, cl
    mov ah, 4ah
    int 21h
    mov si, 81h                         ; command tail: PROGRAM [T]
    mov di, offset fname
skip1:
    lodsb
    cmp al, ' '
    je skip1
copy:
    cmp al, ' '
    jbe named
    stosb
    lodsb
    jmp copy
named:
    mov byte ptr [di], 0
    cmp al, 13
    je noopt
skip2:
    lodsb
    cmp al, ' '
    je skip2
    and al, 0dfh
    cmp al, 'T'
    jne noopt
    mov byte ptr [freeze], 1
noopt:
    mov dx, offset blkname              ; LAUNCH.BLK -> block (optional)
    mov ax, 3d00h
    int 21h
    jc noblk
    mov bx, ax
    mov dx, offset block
    mov cx, 256
    mov ah, 3fh
    int 21h
    mov ah, 3eh
    int 21h
noblk:
    mov ax, ds                          ; DX:AX = DS * 16 + offset block
    mov dx, ax
    mov cl, 4
    shl ax, cl
    mov cl, 12
    shr dx, cl
    add ax, offset block
    adc dx, 0
    mov di, offset tailend              ; decimal, written backwards into the command tail
    mov byte ptr [di], 13
    mov bx, 10
digit:
    mov cx, ax
    mov ax, dx
    xor dx, dx
    div bx
    mov si, ax
    mov ax, cx
    div bx
    add dl, '0'
    dec di
    mov byte ptr [di], dl
    mov dx, si
    mov cx, ax
    or cx, dx
    jnz digit
    dec di
    mov byte ptr [di], ' '
    mov ax, offset tailend
    sub ax, di
    dec di
    mov byte ptr [di], al
    mov word ptr [pb + 2], di
    mov word ptr [pb + 4], cs
    mov word ptr [pb + 8], cs
    mov word ptr [pb + 12], cs
    cmp byte ptr [freeze], 0
    je go
    in al, 21h
    mov byte ptr [oldmask], al
    or al, 1
    out 21h, al
    push es
    mov ax, 40h
    mov es, ax
    cli
    mov word ptr es:[6ch], 0
    mov word ptr es:[6eh], 0
    sti
    pop es
go:
    mov dx, offset fname
    mov bx, offset pb
    mov ax, 4b00h
    int 21h
    mov bx, cs
    mov ds, bx
    mov es, bx
    cli
    mov ss, bx
    mov sp, offset stacktop
    sti
    pushf
    cmp byte ptr [freeze], 0
    je nofreeze
    mov al, byte ptr [oldmask]
    out 21h, al
nofreeze:
    popf
    jc fail
    mov dx, offset outname              ; block -> LAUNCH.OUT
    xor cx, cx
    mov ah, 3ch
    int 21h
    jc noout
    mov bx, ax
    mov dx, offset block
    mov cx, 256
    mov ah, 40h
    int 21h
    mov ah, 3eh
    int 21h
noout:
    mov ah, 4dh
    int 21h
    push ax
    mov bx, offset hex
    mov ah, al
    mov cl, 4
    shr al, cl
    xlatb
    mov byte ptr [emsg + 5], al
    mov al, ah
    and al, 15
    xlatb
    mov byte ptr [emsg + 6], al
    mov dx, offset emsg
    mov ah, 9
    int 21h
    pop ax
    mov ah, 4ch
    int 21h
fail:
    mov dx, offset fmsg
    mov ah, 9
    int 21h
    mov ax, 4cffh
    int 21h
blkname db 'LAUNCH.BLK', 0
outname db 'LAUNCH.OUT', 0
hex     db '0123456789abcdef'
emsg    db 'exit=00', 13, 10, '$'
fmsg    db 'exec failed', 13, 10, '$'
freeze  db 0
oldmask db 0
pb      dw 0, 0, 0, 5ch, 0, 6ch, 0
        db 16 dup(0)
tailend db 0
fname   db 80 dup(0)
block   db 256 dup(0)
        db 512 dup(0)
stacktop label byte
endprog label byte
_TEXT ends
end start
