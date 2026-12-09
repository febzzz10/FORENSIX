/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\ASMAPI.H
 * Owner: Member 1 (Project Lead & Integration)
 * ABI Contract: SMALL memory model (-ms / .MODEL SMALL), cdecl calling
 *               convention, 16-bit near pointers, leading '_' public symbols,
 *               assembled with Microsoft MASM 6.11 (ml /c /Cx /Zm).
 * Preserved Registers: BP, SI, DI, DS, ES, SS, SP, Direction Flag (CLD).
 * ========================================================================= */

#ifndef ASMAPI_H
#define ASMAPI_H

#include "FORENSIC.H"

/* -------------------------------------------------------------------------
 * ASM\SCANNER.ASM (Owner: Member 3)
 * Searches 'buffer' (length <= 32767) for first occurrence of 'signature'.
 * Returns 0-based byte offset in AX, or -1 if not found / invalid args.
 * ------------------------------------------------------------------------- */
extern int asm_find_signature(
    BYTE *buffer,
    WORD  length,
    BYTE *signature,
    WORD  signature_length
);

/* -------------------------------------------------------------------------
 * ASM\CRC16.ASM (Owner: Member 5)
 * Streaming reflected CRC-16/ARC updater (poly 0x8005, reflected 0xA001,
 * init 0x0000, xorout 0x0000; check "123456789" == 0xBB3D).
 * Returns updated 16-bit CRC in AX.
 * ------------------------------------------------------------------------- */
extern WORD asm_crc16_update(
    WORD  current_crc,
    BYTE *buffer,
    WORD  length
);

/* -------------------------------------------------------------------------
 * ASM\BITOPS.ASM (Owner: Member 3)
 * Low-level 8086 bitwise & buffer helpers.
 * ------------------------------------------------------------------------- */
extern WORD asm_swap16(WORD val);
extern WORD asm_popcount16(WORD val);
extern int  asm_memcmp(BYTE *buf1, BYTE *buf2, WORD length);

#endif /* ASMAPI_H */
