; asmenc.inc: the two habits of Davilex's assembler that WASM does not have. Which assembler it was is
; not known (LIKELY MASM or TASM; we have neither), so these macros write its bytes, not its source text.
;
;  - Of the two encodings of `op reg, reg` it takes the "reg, r/m" one (add edi, eax = 03 F8); WASM
;    takes the other (01 C7). ADD_, SUB_ and MOV_ are add, sub and mov between 32-bit registers.
;  - A forward conditional jump gets the 6 bytes of its long form reserved, and what the short form
;    leaves is filled with NOPs. JE_ and JLE_ are je and jle to a label further down.

r_eax   equ     0
r_ecx   equ     1
r_edx   equ     2
r_ebx   equ     3
r_esi   equ     6
r_edi   equ     7

ADD_    macro   d, s
        db      03h, 0C0h + r_&d * 8 + r_&s
        endm
SUB_    macro   d, s
        db      2Bh, 0C0h + r_&d * 8 + r_&s
        endm
MOV_    macro   d, s
        db      8Bh, 0C0h + r_&d * 8 + r_&s
        endm
JE_     macro   label
        je      short label
        db      4 dup (90h)
        endm
JLE_    macro   label
        jle     short label
        db      4 dup (90h)
        endm
