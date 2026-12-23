; cpy732.asm (topo's debug info has this name for the module, with _BLT_SPRITE in it): 0x11bb4-0x11c10.
;
; void __cdecl BLT_SPRITE(void *dst, unsigned char *src, int x, int y, int w, int h, int skip, int pitch)
;
; Copies a w * h picture to column x, row y of a buffer `pitch` bytes wide; colour 0xFF is transparent.
; `skip` is what to add to src after each row. Unlike TRANS_ASM it does not test h.

        .386p
        include asmenc.inc

_TEXT   segment dword public use32 'CODE'
        assume  cs:_TEXT

dst     equ     dword ptr [ebp+08h]
src     equ     dword ptr [ebp+0Ch]
x       equ     dword ptr [ebp+10h]
y       equ     dword ptr [ebp+14h]
w       equ     dword ptr [ebp+18h]
h       equ     dword ptr [ebp+1Ch]
skip    equ     dword ptr [ebp+20h]
pitch   equ     dword ptr [ebp+24h]

        public  _BLT_SPRITE
_BLT_SPRITE proc near
        enter   0, 0
        push    esi
        push    edi
        push    ecx
        push    ebx
        push    edx
        push    eax
        push    ebp
        mov     ecx, w
        cmp     ecx, 0
        JE_     done
        mov     ebx, pitch
        mov     eax, y
        mul     ebx
        mov     edi, dst
        ADD_    edi, eax
        add     edi, x                  ; edi = dst + y * pitch + x
        SUB_    ebx, ecx                ; ebx = from the end of a row to the next
        mov     esi, src
        mov     eax, skip               ; never used: al is overwritten below
        mov     edx, h
row:    mov     ecx, w
pixel:  mov     al, [esi]
        cmp     al, 0FFh
        JE_     next
        mov     [edi], al
next:   inc     esi
        inc     edi
        dec     ecx
        cmp     ecx, 0
        jg      pixel
        ADD_    edi, ebx
        add     esi, skip
        dec     edx
        cmp     edx, 0
        jg      row
done:   pop     ebp
        pop     eax
        pop     edx
        pop     ebx
        pop     ecx
        pop     edi
        pop     esi
        leave
        ret
_BLT_SPRITE endp

_TEXT   ends
        end
