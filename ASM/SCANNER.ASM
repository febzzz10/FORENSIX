; =========================================================================
; FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
; File: ASM\SCANNER.ASM
; Owner: Member 3 (8086 MASM Signature Scanner)
; Assembler: Microsoft MASM 6.11 (ml /c /Cx /Zm) - Pure 8086, SMALL model
; ABI: Turbo C 3.0 cdecl (caller cleanup, near pointers, preserve
;      BP, SI, DI, DS, ES, SS, SP, and DF=0)
; =========================================================================

.8086
.MODEL SMALL
.CODE

PUBLIC _asm_find_signature

; -------------------------------------------------------------------------
; int asm_find_signature(
;     BYTE *buffer,           ; [bp+4]
;     WORD  length,           ; [bp+6]
;     BYTE *signature,        ; [bp+8]
;     WORD  signature_length  ; [bp+10]
; );
; Returns 0-based byte offset in AX (0..32766), or -1 (0FFFFh) if not found
; or invalid arguments (NULL ptr, len==0, sig_len==0, sig_len>len, len>32767).
; -------------------------------------------------------------------------
_asm_find_signature PROC NEAR
    push bp
    mov  bp, sp
    push si
    push di
    push es

    push ds
    pop  es
    cld

    ; Validate buffer pointer != NULL
    mov  di, [bp+4]
    test di, di
    jz   short scan_not_found

    ; Validate signature pointer != NULL
    mov  si, [bp+8]
    test si, si
    jz   short scan_not_found

    ; Validate length != 0 and length <= 32767 (signed 16-bit safety guard)
    mov  cx, [bp+6]
    test cx, cx
    jz   short scan_not_found
    cmp  cx, 32767
    ja   short scan_not_found

    ; Validate signature_length != 0 and signature_length <= length
    mov  dx, [bp+10]
    test dx, dx
    jz   short scan_not_found
    cmp  dx, cx
    ja   short scan_not_found

    ; Number of valid start positions = length - signature_length + 1
    sub  cx, dx
    inc  cx

    ; First signature byte in AL for REPNE SCASB
    mov  al, [si]

scan_loop:
    repne scasb
    jne  short scan_not_found

    ; First byte matched at (DI - 1). If signature_length == 1, done.
    cmp  dx, 1
    je   short scan_found

    ; Compare remaining (signature_length - 1) bytes
    push cx
    push di
    mov  si, [bp+8]
    inc  si
    mov  cx, dx
    dec  cx
    repe cmpsb
    je   short scan_full_match

    ; Mismatch: restore scan cursor and remaining start-position count
    pop  di
    pop  cx
    jcxz scan_not_found
    jmp  short scan_loop

scan_full_match:
    pop  di
    pop  cx

scan_found:
    dec  di
    mov  ax, di
    sub  ax, [bp+4]
    jmp  short scan_done

scan_not_found:
    mov  ax, 0FFFFh

scan_done:
    cld
    pop  es
    pop  di
    pop  si
    pop  bp
    ret
_asm_find_signature ENDP

END
