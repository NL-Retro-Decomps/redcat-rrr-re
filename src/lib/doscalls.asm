; doscalls.asm (Davilex SOUNDLIB; REKEN's debug info names the module and its 15 publics): 0x2a8a4-0x2b4a5.
; DOS, DPMI and hardware calls for protected mode under DOS/4GW. All cdecl. The module's data is in its
; code segment, between the functions.

        .386p
        include asmenc.inc

; the order of REKEN's debug info
        public  _SETVOLUME
        public  _INWINDOWS
        public  _AllocLowMem
        public  _FreeLowMem
        public  _RealPtr
        public  _MEMORYMOVE
        public  _MEMORYSET
        public  _TPRINT
        public  _TEXTCURSOR
        public  _GETHEARTBEAT
        public  _DBUG
        public  _CHANGEDIRECTORY
        public  _CD_INIT
        public  _INSTALLSERVICEROUTINE
        public  _RESTORESERVICEROUTINE

_TEXT   segment dword public use32 'CODE'
        assume  cs:_TEXT, ds:_TEXT

arg1    equ     dword ptr [ebp+08h]
arg2    equ     dword ptr [ebp+0Ch]
arg3    equ     dword ptr [ebp+10h]
arg4    equ     dword ptr [ebp+14h]
arg5    equ     dword ptr [ebp+18h]

ENTER_  macro   locals
        enter   locals, 0
        push    ebx
        push    ecx
        push    edx
        push    esi
        push    edi
        push    es
        push    ds
        endm
LEAVE_  macro
        pop     ds
        pop     es
        pop     edi
        pop     esi
        pop     edx
        pop     ecx
        pop     ebx
        leave
        ret
        endm

; void *AllocLowMem(unsigned long size, short *selector)
; DPMI 0100h: a block below 1 MB, for the sound card's DMA. Its linear address, or 0.
_AllocLowMem proc near
        ENTER_  0
        mov     ebx, arg1
        add     ebx, 15
        shr     ebx, 4                  ; in 16-byte paragraphs
        mov     eax, 0100h
        int     31h
        JB_     al_fail
        shl     eax, 4                  ; real-mode segment -> linear address
        mov     ebx, arg2
        mov     [ebx], dx
        jmp     short al_done
al_fail: XOR_   eax, eax
al_done: LEAVE_
_AllocLowMem endp

; void FreeLowMem(int selector): DPMI 0101h
_FreeLowMem proc near
        ENTER_  0
        mov     eax, 0101h
        mov     edx, arg1
        int     31h
        LEAVE_
_FreeLowMem endp

; unsigned long RealPtr(void *linear): the real-mode segment:offset of an address below 1 MB
_RealPtr proc near
        ENTER_  0
        mov     eax, arg1
        MOV_    edx, eax
        and     eax, 0Fh
        and     edx, 0FFFF0h
        shl     edx, 12
        ADD_    eax, edx
        LEAVE_
_RealPtr endp

; void MEMORYMOVE(void *dst, void *src, unsigned n): upwards only, so not for overlapping blocks
_MEMORYMOVE proc near
        ENTER_  0
        push    ds
        pop     es
        mov     esi, arg2
        mov     edi, arg1
        mov     ecx, arg3
        push    ecx
        shr     ecx, 2
        rep     movsd
        pop     ecx
        and     ecx, 3
        rep     movsb
        LEAVE_
_MEMORYMOVE endp

; void MEMORYSET(void *dst, int value, unsigned n)
_MEMORYSET proc near
        ENTER_  0
        push    ds
        pop     es
        mov     edi, arg1
        mov     ecx, arg3
        mov     eax, arg2
        MOV_    ah, al
        push    ax                      ; the byte four times in eax
        push    ax
        pop     eax
        push    ecx
        shr     ecx, 2
        rep     stosd
        pop     ecx
        and     ecx, 3
        rep     stosb
        LEAVE_
_MEMORYSET endp

; void TPRINT(int x, int y, int len, char *text, int attr)
; Text into the 80 x 25 colour text screen, clipped to the row and padded with spaces to len. len 0 is
; the text's own length; text 0 prints spaces only.
_TPRINT proc near
        ENTER_  0
        mov     esi, arg4
        cmp     arg3, 0
        JNE_    tp_len
        OR_     esi, esi
        je      tp_done
        MOV_    edi, esi                ; strlen
        XOR_    eax, eax
        mov     ecx, 0FFFFFFFFh
        repne   scasb
        neg     ecx
        dec     ecx                     ; one more than the length: the 0 is counted, and prints a space
        mov     arg3, ecx
tp_len: mov     eax, arg2
        OR_     eax, eax
        js      tp_done
        cmp     eax, 25
        jg      tp_done
        mov     eax, arg1
        cmp     eax, 79
        jg      tp_done
        OR_     eax, eax
        JNS_    tp_right
        neg     eax                     ; starts left of the screen: skip that much
        OR_     esi, esi
        JE_     tp_cut
        ADD_    esi, eax
tp_cut: sub     arg3, eax
        JS_     tp_done
        JE_     tp_done
        mov     arg1, 0
tp_right:
        add     eax, arg3
        dec     eax
        cmp     eax, 79
        JLE_    tp_draw
        sub     eax, 79
        sub     arg3, eax
        JS_     tp_done
tp_draw:
        mov     edi, 0B8000h
        mov     eax, 160
        mul     arg2
        ADD_    edi, eax
        mov     eax, arg1
        shl     eax, 1
        ADD_    edi, eax
        mov     eax, arg5
        MOV_    ah, al
        mov     ecx, arg3
        OR_     esi, esi
        JE_     tp_pad
tp_char: lodsb
        OR_     al, al
        JE_     tp_pad
        stosw
        loop    tp_char
        JMP_    tp_done
tp_pad: mov     al, ' '
        db      0F3h                    ; rep, in front of the operand-size prefix
        stosw
tp_done: LEAVE_
_TPRINT endp

; void TEXTCURSOR(int x, int y): BIOS 02h
_TEXTCURSOR proc near
        ENTER_  0
        mov     eax, arg2
        mov     edx, arg1
        MOV_    dh, al
        mov     ah, 2
        mov     bh, 0
        int     10h
        LEAVE_
_TEXTCURSOR endp

; int GETHEARTBEAT(void): the BIOS tick count
_GETHEARTBEAT proc near
        db      67h, 0A1h               ; mov eax, ds:[046Ch], with a 16-bit address
        dw      046Ch
        ret
_GETHEARTBEAT endp

; void DBUG(int value, int x, int y): 8 hex digits on the monochrome screen, last digit first
_DBUG proc near
        ENTER_  0
        mov     edi, 0B0000h
        mov     eax, 160
        mul     arg3
        ADD_    edi, eax
        add     edi, arg2
        add     edi, arg2
        add     edi, 16
        mov     edx, arg1
DIGIT_  macro
        local   low_, put_
        MOV_    eax, edx
        and     eax, 0Fh
        shr     edx, 4
        cmp     eax, 9
        JLE_    low_
        sub     eax, 10
        add     eax, 'A'
        jmp     short put_
low_:   add     eax, '0'
put_:   mov     [edi], al
        sub     edi, 2
        endm
        DIGIT_
        DIGIT_
        DIGIT_
        DIGIT_
        DIGIT_
        DIGIT_
        DIGIT_
        DIGIT_
        LEAVE_
_DBUG endp

; short CHANGEDIRECTORY(int, int, int, char *path): drive and directory; 1, or 0 when it fails. The
; path is the fourth argument; what the first three are for is not known (no code reads them).
_CHANGEDIRECTORY proc near
        ENTER_  0
        mov     esi, arg4
        cmp     byte ptr [esi+1], ':'
        JNE_    cd_dir
        lodsb
        cmp     al, 'a'
        JB_     cd_up
        cmp     al, 'z'
        JA_     cd_up
        sub     al, 20h
cd_up:  cmp     al, 'A'
        JB_     cd_fail
        cmp     al, 'Z'
        JA_     cd_fail
        sub     al, 'A'
        XOR_    ah, ah
        MOV_    dx, ax
        mov     ah, 0Eh                 ; select drive
        int     21h
        JB_     cd_fail
        inc     esi                     ; past the ':'
cd_dir: MOV_    edx, esi
        mov     ah, 3Bh                 ; chdir
        int     21h
        JB_     cd_fail
        mov     ax, 1
cd_done: LEAVE_
cd_fail: XOR_   ax, ax
        jmp     cd_done
_CHANGEDIRECTORY endp

; short CD_INIT(void): the drive number of the CD-ROM: the current drive if that is one, else the first.
; -1 = no MSCDEX, -2 = no CD-ROM drive, -3 = MSCDEX older than 2.10
_CD_INIT proc near
drive   equ     word ptr [ebp-8]
        ENTER_  8
        XOR_    eax, eax
        mov     ax, 1900h               ; current drive
        int     21h
        XOR_    ah, ah
        mov     drive, ax
        MOV_    cx, ax
        mov     ax, 150Bh               ; is drive cx a CD-ROM?
        XOR_    bx, bx
        int     2Fh
        cmp     bx, 0ADADh              ; MSCDEX's signature
        JE_     ci_there
        mov     ax, -1
        JMP_    ci_done
ci_there:
        OR_     ax, ax
        JNE_    ci_version
        mov     ax, 1500h               ; how many (bx), from which drive (cx)
        XOR_    bx, bx
        int     2Fh
        OR_     bx, bx
        JNE_    ci_first
        mov     ax, -2
        JMP_    ci_done
ci_first: mov   drive, cx
ci_version:
        mov     ax, 150Ch               ; version in bx
        int     2Fh
        cmp     bx, 020Ah
        JGE_    ci_ok
        mov     ax, -3
        JMP_    ci_done
ci_ok:  mov     ax, drive
ci_done: LEAVE_
_CD_INIT endp

; void cd_request(int drive, void *request): MSCDEX 1510h, a device driver request at es:bx. Our name:
; the debug info has none, so it is not a public, and nothing in RRR calls it.
cd_request:                             ; a label: a proc would be in the debug info
        ENTER_  0
        mov     eax, arg2
        MOV_    edx, eax
        and     eax, 0Fh
        and     edx, 0FFFF0h
        shr     edx, 4
        MOV_    bx, ax
        mov     es, dx
        mov     eax, 1510h
        mov     ecx, arg1
        int     2Fh
        LEAVE_

; int INWINDOWS(void): 1 under Windows (int 2Fh 1600h: al is 0 or 80h without it)
_INWINDOWS proc near
        mov     eax, 1600h
        int     2Fh
        test    al, 7Fh
        JE_     iw_no
        mov     eax, 1
        JMP_    iw_done
iw_no:  mov     eax, 0
iw_done: ret
_INWINDOWS endp

voltbl  db      512 dup (0)             ; SETVOLUME uses 256 of them

; void SETVOLUME(unsigned char *samples, int n, int volume): scales unsigned 8-bit samples in place
; around 80h; volume 256 = unchanged
_SETVOLUME proc near
        ENTER_  0
        mov     esi, arg1
        mov     ebx, arg3
        mov     edi, offset voltbl
        mov     ecx, 0
sv_tbl: MOV_    eax, ecx
        sub     eax, 80h
        imul    ebx
        sar     eax, 8
        add     eax, 80h
        mov     [edi], al
        inc     edi
        inc     ecx
        cmp     ecx, 100h
        jne     sv_tbl
        mov     ecx, arg2
        XOR_    eax, eax
        mov     edi, offset voltbl
sv_next: mov    al, [esi]
        mov     al, [edi+eax]
        mov     [esi], al
        inc     esi
        dec     ecx
        jne     sv_next
        LEAVE_
_SETVOLUME endp

old_off dd      0                       ; the timer interrupt's old handler, as a far pointer
old_sel dw      0
our_ds  dw      0
ticks   dw      0                       ; adds up divisor; its carry is the BIOS's 18.2 Hz tick
service dd      0                       ; the C function to call
old_esp dd      0
old_ss  dw      0
        db      1024 dup (0)            ; the stack service runs on
stktop  label   byte
divisor dw      0                       ; the timer's, 0 = 65536

; void INSTALLSERVICEROUTINE(void (*service)(void), int hz): calls service hz times a second from the
; timer interrupt. Up to 18 leaves the timer at its own 18.2; divisor is then 0, so `ticks` never carries
; and the old handler (the BIOS clock) is not called at all.
_INSTALLSERVICEROUTINE proc near
        ENTER_  0
        XOR_    ax, ax
        cmp     arg2, 0
        JE_     is_set
        cmp     arg2, 18
        JLE_    is_set
        mov     dx, 12h                 ; 1234DCh = 1193180 Hz
        mov     ax, 34DCh
        mov     ebx, arg2
        div     bx
is_set: mov     divisor, ax
        cli
        mov     eax, arg1
        mov     service, eax
        STSEG_  our_ds, ds
        push    es
        mov     ax, cs
        mov     es, ax
        mov     ebx, offset timer
        mov     cl, 0
        call    swap_irq
        mov     old_off, ebx
        STSEG_  old_sel, es
        pop     es
        mov     al, 36h                 ; channel 0, low byte then high, mode 3
        out     43h, al
        mov     ax, divisor
        out     40h, al
        MOV_    al, ah
        out     40h, al
        sti
        LEAVE_
_INSTALLSERVICEROUTINE endp

; void RESTORESERVICEROUTINE(void): the old speed and handler
_RESTORESERVICEROUTINE proc near
        cli
        mov     al, 36h
        out     43h, al
        XOR_    al, al
        out     40h, al
        out     40h, al
        push    es
        mov     ebx, old_off
        LDSEG_  es, old_sel
        mov     cl, 0
        call    swap_irq
        pop     es
        sti
        ret
_RESTORESERVICEROUTINE endp

; the timer interrupt's handler
timer   proc near
        push    eax
        push    ds
        db      2Eh                     ; cs:
        LDSEG_  ds, our_ds
        push    es
        db      2Eh                     ; cs:
        LDSEG_  es, our_ds
        push    gs
        push    fs
        pushad
        cli
        mov     old_esp, esp
        STSEG_  old_ss, ss
        LDSEG_  ss, our_ds
        mov     esp, offset stktop
        sti
        call    service
        cli
        LDSEG_  ss, old_ss
        mov     esp, old_esp
        sti
        popad
        pop     fs
        pop     gs
        pop     es
        mov     ax, divisor
        add     ticks, ax
        JAE_    ti_eoi
        pop     ds                      ; time for the old handler, which ends the interrupt itself
        pop     eax
        jmp     fword ptr cs:old_off
ti_eoi: mov     al, 20h
        out     20h, al
        pop     ds
        pop     eax
        iretd
timer   endp

; IRQ cl gets the handler es:ebx; returns the old one in es:ebx
swap_irq proc near
        push    eax
        push    ecx
        push    edx
        push    ebx
        push    ecx
        mov     ax, 0400h               ; DPMI version: dh, dl = the two controllers' first interrupt
        int     31h
        pop     ecx
        pop     ebx
        MOV_    al, cl
        cmp     al, 8
        JB_     sw_master
        MOV_    dh, dl
        sub     al, 8
sw_master:
        ADD_    al, dh
        push    ds
        push    es
        push    ebx
        mov     ah, 35h                 ; get the vector
        int     21h
        pop     edx
        pop     ds
        push    es
        push    ebx
        mov     ah, 25h                 ; set it to ds:edx
        int     21h
        pop     ebx
        pop     es
        pop     ds
        pop     edx
        pop     ecx
        pop     eax
        ret
swap_irq endp

_TEXT   ends
        end
