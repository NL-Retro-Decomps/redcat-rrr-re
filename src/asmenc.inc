; asmenc.inc: three habits of Davilex's assembler that WASM does not have. Which assembler it was is
; not known (LIKELY MASM or TASM; we have neither), so these macros write its bytes, not its source text.
;
;  - Of the two encodings of `op reg, reg` it takes the "reg, r/m" one (add edi, eax = 03 F8); WASM
;    takes the other (01 C7). ADD_, SUB_, XOR_, OR_ and MOV_ are that, for registers of any one size.
;  - A forward jump gets the bytes of its long form reserved (6, or 5 for jmp), and what the short form
;    leaves is filled with NOPs. JE_, JNE_ ... JMP_ are those jumps to a label further down. A forward
;    jump without NOPs in the game was written `short`.
;  - It leaves out the operand-size prefix of a move between a segment register and memory, which the
;    processor does not need; WASM writes it. LDSEG_ and STSEG_ are those moves.

t_eax   equ     00h                     ; 00h + n: 32-bit register n; 10h + n: 16-bit; 20h + n: 8-bit
t_ecx   equ     01h
t_edx   equ     02h
t_ebx   equ     03h
t_esi   equ     06h
t_edi   equ     07h
t_ax    equ     10h
t_cx    equ     11h
t_dx    equ     12h
t_bx    equ     13h
t_al    equ     20h
t_cl    equ     21h
t_dl    equ     22h
t_ah    equ     24h
t_dh    equ     26h

RR_     macro   op, d, s
        if      t_&d ge 20h
        db      op - 1
        else
        if      t_&d ge 10h
        db      66h
        endif
        db      op
        endif
        db      0C0h + (t_&d and 0Fh) * 8 + (t_&s and 0Fh)
        endm
ADD_    macro   d, s
        RR_     03h, d, s
        endm
OR_     macro   d, s
        RR_     0Bh, d, s
        endm
SUB_    macro   d, s
        RR_     2Bh, d, s
        endm
XOR_    macro   d, s
        RR_     33h, d, s
        endm
MOV_    macro   d, s
        RR_     8Bh, d, s
        endm

JE_     macro   label
        je      short label
        db      4 dup (90h)
        endm
JNE_    macro   label
        jne     short label
        db      4 dup (90h)
        endm
JLE_    macro   label
        jle     short label
        db      4 dup (90h)
        endm
JGE_    macro   label
        jge     short label
        db      4 dup (90h)
        endm
JB_     macro   label
        jb      short label
        db      4 dup (90h)
        endm
JAE_    macro   label
        jae     short label
        db      4 dup (90h)
        endm
JA_     macro   label
        ja      short label
        db      4 dup (90h)
        endm
JS_     macro   label
        js      short label
        db      4 dup (90h)
        endm
JNS_    macro   label
        jns     short label
        db      4 dup (90h)
        endm
JMP_    macro   label
        jmp     short label
        db      3 dup (90h)
        endm

s_es    equ     0
s_ss    equ     2
s_ds    equ     3

LDSEG_  macro   sreg, var               ; mov sreg, var
        db      8Eh, 05h + s_&sreg * 8
        dd      offset var
        endm
STSEG_  macro   var, sreg               ; mov var, sreg
        db      8Ch, 05h + s_&sreg * 8
        dd      offset var
        endm
