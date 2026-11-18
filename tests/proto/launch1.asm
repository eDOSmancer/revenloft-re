; Prototype launcher for running the whole CODE.1 (or CODE.2) in a test, in place of the game's own launcher
; (docs/REFACTOR.md, section 5.6).  The programs take one argument: the linear address, in decimal, of a 256-byte
; configuration block that the launcher owns.  This 16-bit .COM program keeps such a block (all zero: byte 0x64 = 0
; makes the program read SOUND.CFG itself), starts the file named below with the block's address as argument,
; and prints the program's exit code as "exit=XX" (hex) when it returns.
;   wasm launch1.asm;  wlink format dos com name launch1 file launch1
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
    jc fail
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
    mov ax, 4cffh
    int 21h
fname   db 'CODE.1', 0
hex     db '0123456789abcdef'
emsg     db 'exit=00', 13, 10, '$'
pb      dw 0, 0, 0, 5ch, 0, 6ch, 0
        db 16 dup(0)
tailend db 0
block   db 256 dup(0)
        db 256 dup(0)
stacktop label byte
endprog label byte
_TEXT ends
end start
