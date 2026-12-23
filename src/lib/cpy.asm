; cpy.asm (REKEN's debug info names the module and _trans_cpy): 0x32c78-0x32ccc.
;
; void __cdecl trans_cpy(void *dst, unsigned char *src, int w, int h, int skip, int pitch)
;
; Copies a w * h picture to dst in a buffer `pitch` bytes wide; colour 0xFF is transparent, `skip` is
; what to add to src after each row. src/cpy732.asm's BLT_SPRITE is the same loop with x and y.

        .386p
        include asmenc.inc

_TEXT   segment dword public use32 'CODE'
        assume  cs:_TEXT

dst     equ     dword ptr [ebp+08h]
src     equ     dword ptr [ebp+0Ch]
w       equ     dword ptr [ebp+10h]
h       equ     dword ptr [ebp+14h]
skip    equ     dword ptr [ebp+18h]
pitch   equ     dword ptr [ebp+1Ch]

        public  _trans_cpy
_trans_cpy proc near
        enter   0, 0
        push    esi
        push    edi
        push    ecx
        push    ebx
        push    edx
        mov     ecx, w
        cmp     ecx, 0
        JLE_    done
        mov     edx, h
        cmp     edx, 0
        JLE_    done
        mov     edi, dst
        mov     esi, src
        mov     ebx, pitch
        SUB_    ebx, ecx                ; from the end of a row to the next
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
done:   pop     edx
        pop     ebx
        pop     ecx
        pop     edi
        pop     esi
        leave
        ret
_trans_cpy endp

_TEXT   ends
        end
