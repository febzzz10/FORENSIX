.MODEL SMALL
.CODE

PUBLIC _asm_add

_asm_add PROC NEAR
    push bp
    mov  bp, sp
    mov  ax, [bp+4]
    add  ax, [bp+6]
    pop  bp
    ret
_asm_add ENDP

END
