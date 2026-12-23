; trans.asm (topo's debug info has this name for the module, with TRANS_ASM in it): 0x17d94-0x17e0a.
;
; void __cdecl TRANS_ASM(void *dst, unsigned char *src, unsigned char *trans, int x, int y, int w, int h,
;                        int skip, int pitch)
;
; BLT_SPRITE with a translucency table: each pixel becomes trans[(old << 8) + new], colour 0xFF is
; skipped. Rows and columns are counted in 16 bits (dx, cx).

        .386p
        include asmenc.inc

_TEXT   segment dword public use32 'CODE'
        assume  cs:_TEXT

dst     equ     dword ptr [ebp+08h]
src     equ     dword ptr [ebp+0Ch]
trans   equ     dword ptr [ebp+10h]
x       equ     dword ptr [ebp+14h]
y       equ     dword ptr [ebp+18h]
w       equ     dword ptr [ebp+1Ch]
h       equ     dword ptr [ebp+20h]
skip    equ     dword ptr [ebp+24h]
pitch   equ     dword ptr [ebp+28h]

        public  _TRANS_ASM
_TRANS_ASM proc near
        enter   0, 0
        push    eax
        push    ebx
        push    ecx
        push    edx
        push    esi
        push    edi
        mov     edi, dst
        mov     esi, src
        mov     eax, pitch
        mul     y
        add     eax, x
        ADD_    edi, eax                ; edi = dst + y * pitch + x
        mov     edx, w
        cmp     edx, 0
        JLE_    done
        mov     edx, h
        cmp     edx, 0
        JLE_    done
        mov     ebx, pitch
        sub     ebx, w                  ; ebx = from the end of a row to the next
        push    esi
        mov     esi, trans
        MOV_    eax, esi
        pop     esi
row:    mov     ecx, w
        push    ebx
        push    edx
pixel:  mov     bl, [esi]               ; the upper half of ebx is 0 as long as pitch - w < 65536
        cmp     bl, 0FFh
        JE_     next
        mov     bh, [edi]
        MOV_    edx, esi
        MOV_    esi, eax
        ADD_    esi, ebx
        mov     bl, [esi]
        MOV_    esi, edx
        mov     [edi], bl
next:   inc     esi
        inc     edi
        dec     cx
        jnz     pixel
        pop     edx
        pop     ebx
        ADD_    edi, ebx
        add     esi, skip
        dec     dx
        jnz     row
done:   pop     edi
        pop     esi
        pop     edx
        pop     ecx
        pop     ebx
        pop     eax
        leave
        ret
_TRANS_ASM endp

_TEXT   ends
        end
