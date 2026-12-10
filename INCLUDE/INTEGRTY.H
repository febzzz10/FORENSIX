/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\INTEGRTY.H
 * Owner: Member 5 (Integrity Verification Engine)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Reflected CRC-16/ARC (poly=0x8005, reflected=0xA001, init=0x0000)
 *          checksum computation, comparison, and C/MASM parity support.
 * Disclaimer: CRC-16/ARC detects accidental corruption and unintended
 *             modification ONLY. It is NOT a cryptographic hash and does
 *             not provide tamper-resistant authentication.
 * ========================================================================= */

#ifndef INTEGRTY_H
#define INTEGRTY_H

#include "FORENSIC.H"
#include "EVIDENCE.H"

#define CRC16_ARC_INIT   0x0000U
#define CRC16_ARC_POLY   0xA001U
#define CRC16_ARC_CHECK  0xBB3DU  /* Standard check for ASCII "123456789" */

/* C reference CRC-16/ARC updater mirroring asm_crc16_update() contract.
 * Returns init_crc unchanged if buf == NULL or len == 0. */
WORD c_crc16_update(WORD init_crc, const BYTE *buf, WORD len);

/* Compute chunked 4KB CRC-16/ARC on an open EvidenceCtx strictly via
 * EVIDENCE.H (read-only). use_asm=1 -> CRC16.ASM, use_asm=0 -> C reference.
 * Returns FX_OK on success, or negative FX_ERR_* on error. */
int crc16_evidence(EvidenceCtx *ctx, WORD *out_crc, int use_asm);

/* Compute chunked 4KB CRC-16/ARC on a file path (e.g. RECOVER\REC_0001.BMP)
 * opened strictly read-only ("rb").
 * Returns FX_OK on success, or negative FX_ERR_* on error. */
int crc16_file(const char *path, WORD *out_crc, int use_asm);

/* Compare two CRC-16/ARC checksums: returns 1 (MATCH) or 0 (MISMATCH). */
int crc16_compare(WORD crc_a, WORD crc_b);

/* Print formatted CRC-16/ARC integrity summary (with non-crypto notice). */
void crc16_print_report(const char *label, WORD crc_val, int used_asm);

/* Print formatted CRC-16/ARC comparison (MATCH vs MISMATCH). */
void crc16_print_compare(
    const char *label_a,
    WORD        crc_a,
    const char *label_b,
    WORD        crc_b
);

#endif /* INTEGRTY_H */
