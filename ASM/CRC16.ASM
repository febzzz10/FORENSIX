; =========================================================================
; FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
; File: ASM\CRC16.ASM
; Owner: Member 5 (Integrity Verification Engine)
; Assembler: Microsoft MASM 6.11 (ml /c /Cx /Zm) - Pure 8086, SMALL model
; Algorithm: Reflected CRC-16/ARC (poly=0x8005, reflected=0xA001,
;            init=0x0000, refin=true, refout=true, xorout=0x0000;
;            standard check "123456789" == 0xBB3D).
; Note: Accidental corruption/change detection ONLY (non-cryptographic).
; ABI: Turbo C 3.0 cdecl (caller cleanup, near pointers, preserve
;      BP, SI, DI, DS, ES, SS, SP).
; =========================================================================

.8086
.MODEL SMALL
.CODE

PUBLIC _asm_crc16_update

; -------------------------------------------------------------------------
; WORD asm_crc16_update(
;     WORD  current_crc,      ; [bp+4]
;     BYTE *buffer,           ; [bp+6]
;     WORD  length            ; [bp+8]
; );
; Returns updated 16-bit CRC-16/ARC value in AX.
; If buffer == NULL or length == 0, returns current_crc unchanged.
; -------------------------------------------------------------------------
_asm_crc16_update PROC NEAR
    push bp
    mov  bp, sp
    push si

    mov  ax, [bp+4]         ; AX = current_crc
    mov  si, [bp+6]         ; SI = buffer (near pointer)
    mov  cx, [bp+8]         ; CX = length

    test si, si
    jz   short crc_done
    test cx, cx
    jz   short crc_done

    mov  dx, 0A001h         ; Reflected polynomial 0xA001

crc_byte_loop:
    xor  al, [si]           ; AX ^= (WORD)(*buffer)
    inc  si
    mov  bl, 8

crc_bit_loop:
    shr  ax, 1              ; Shift LSB into Carry Flag (pure 8086)
    jnc  short crc_no_xor
    xor  ax, dx
crc_no_xor:
    dec  bl
    jnz  short crc_bit_loop

    loop crc_byte_loop

crc_done:
    pop  si
    pop  bp
    ret
_asm_crc16_update ENDP

END
