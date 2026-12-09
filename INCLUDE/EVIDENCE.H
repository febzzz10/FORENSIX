/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\EVIDENCE.H
 * Owner: Member 2 (Evidence Manager & Hex Analyzer)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Read-only binary evidence I/O gateway with 32-bit offsets.
 * ========================================================================= */

#ifndef EVIDENCE_H
#define EVIDENCE_H

#include "FORENSIC.H"

/* Open evidence file strictly read-only ("rb"), measure 32-bit size, rewind.
 * Returns FX_OK (0) on success, or negative FX_ERR_* code on failure. */
int ev_open(EvidenceCtx *ctx, const char *path);

/* Safely close FILE handle and zero out EvidenceCtx state. */
void ev_close(EvidenceCtx *ctx);

/* Seek to 32-bit 'offset' and read up to 'size' bytes into 'buf'.
 * Safely clamps partial final chunks and returns 0 at/beyond EOF.
 * Returns actual number of bytes read (0..size). */
WORD ev_read_chunk(EvidenceCtx *ctx, DWORD offset, BYTE *buf, WORD size);

/* Returns 1 if ctx has an open evidence file, 0 otherwise. */
int ev_is_open(const EvidenceCtx *ctx);

/* Returns 32-bit evidence file size in bytes (0UL if not open). */
DWORD ev_get_size(const EvidenceCtx *ctx);

/* Print formatted evidence metadata to stdout. */
void ev_print_metadata(const EvidenceCtx *ctx);

#endif /* EVIDENCE_H */
