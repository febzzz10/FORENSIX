/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\SCANNER.H
 * Owner: Member 3 (8086 MASM Signature Scanner)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Chunked binary signature scanner (BMP, JPEG, PDF, PNG, ZIP)
 *          with 16-byte sliding overlap and C/MASM parity support.
 * ========================================================================= */

#ifndef SCANNER_H
#define SCANNER_H

#include "FORENSIC.H"
#include "EVIDENCE.H"

/* C reference matcher mirroring asm_find_signature() contract exactly.
 * Used for C vs. MASM parity verification and Phase 7 benchmarking. */
int c_find_signature(
    BYTE *buffer,
    WORD  length,
    BYTE *signature,
    WORD  signature_length
);

/* Scan open evidence in 4,096-byte chunks with 16-byte sliding overlap.
 * use_asm = 1 -> calls 8086 MASM asm_find_signature()
 * use_asm = 0 -> calls C reference c_find_signature()
 * Populates results[0..*out_count-1] sorted by ascending 32-bit offset.
 * Returns FX_OK on success, or negative FX_ERR_* code on error. */
int scan_evidence_signatures(
    EvidenceCtx *ctx,
    ScanResult  *results,
    WORD         max_results,
    int          use_asm,
    WORD        *out_count
);

/* Map FMT_* constant to display name ("BMP", "JPEG", "PDF", "PNG", "ZIP"). */
const char *sig_format_name(BYTE fmt_id);

/* Print formatted signature detection summary table to stdout. */
void sig_print_results(const ScanResult *results, WORD count, int used_asm);

#endif /* SCANNER_H */
