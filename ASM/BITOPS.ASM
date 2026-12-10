; =========================================================================
; FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
; File: ASM\BITOPS.ASM
; Owner: Member 3 (8086 MASM Signature Scanner)
; Assembler: Microsoft MASM 6.11 (ml /c /Cx /Zm) - Pure 8086, SMALL model
; ABI: Turbo C 3.0 cdecl (caller cleanup, near pointers, preserve
;      BP, SI, DI, DS, ES, SS, SP, and DF=0)
; =========================================================================

.8086
.MODEL SMALL
.CODE

PUBLIC _asm_swap16
PUBLIC _asm_popcount16
PUBLIC _asm_memcmp

; -------------------------------------------------------------------------
; WORD asm_swap16(WORD val);
; Swaps high and low bytes of a 16-bit unsigned integer (endian conversion).
; -------------------------------------------------------------------------
_asm_swap16 PROC NEAR
    push bp
    mov  bp, sp
    mov  ax, [bp+4]
    xchg al, ah
    pop  bp
    ret
_asm_swap16 ENDP

; -------------------------------------------------------------------------
; WORD asm_popcount16(WORD val);
; Counts the number of set bits (1s) in a 16-bit unsigned integer.
; -------------------------------------------------------------------------
_asm_popcount16 PROC NEAR
    push bp
    mov  bp, sp
    mov  dx, [bp+4]
    xor  ax, ax
    mov  cx, 16

pop_loop:
    shr  dx, 1
    adc  ax, 0
    loop pop_loop

    pop  bp
    ret
_asm_popcount16 ENDP

; -------------------------------------------------------------------------
; int asm_memcmp(BYTE *buf1, BYTE *buf2, WORD length);
; Compares 'length' unsigned bytes at buf1 and buf2.
; Returns 0 if equal (or length==0), -1 if buf1 < buf2, +1 if buf1 > buf2.
; -------------------------------------------------------------------------
_asm_memcmp PROC NEAR
    push bp
    mov  bp, sp
    push si
    push di
    push es

    mov  si, [bp+4]
    mov  di, [bp+6]
    mov  cx, [bp+8]
    xor  ax, ax

    test cx, cx
    jz   short mc_done

    push ds
    pop  es
    cld
    repe cmpsb
    je   short mc_done
    jb   short mc_less

    mov  ax, 1
    jmp  short mc_done

mc_less:
    mov  ax, 0FFFFh

mc_done:
    cld
    pop  es
    pop  di
    pop  si
    pop  bp
    ret
_asm_memcmp ENDP

END
