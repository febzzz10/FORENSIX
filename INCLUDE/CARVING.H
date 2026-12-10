/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\CARVING.H
 * Owner: Member 4 (File Carving & Recovery)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Contiguous file carving & structural validation for BMP, JPEG,
 *          and PDF into RECOVER\ with strict DOS 8.3 output naming.
 * ========================================================================= */

#ifndef CARVING_H
#define CARVING_H

#include "FORENSIC.H"
#include "EVIDENCE.H"
#include "SCANNER.H"

/* Detailed per-candidate carving outcome codes */
#define CARVE_OK           0
#define CARVE_INVALID_HDR  1
#define CARVE_TRUNCATED    2
#define CARVE_UNSUPPORTED  3
#define CARVE_IO_ERR       4

/* Safe contiguous carving upper bounds */
#define CARVE_MAX_BMP_SIZE  4194304UL
#define CARVE_MAX_JPEG_SIZE 2097152UL
#define CARVE_MAX_PDF_SIZE  4194304UL

/* Validate and (if structurally valid) stream-carve a single signature
 * candidate into RECOVER\REC_XXXX.EXT.
 * Returns one of CARVE_OK, CARVE_INVALID_HDR, CARVE_TRUNCATED,
 * CARVE_UNSUPPORTED, or CARVE_IO_ERR. */
int carve_single_candidate(
    EvidenceCtx      *ctx,
    const ScanResult *cand,
    WORD              seq_num,
    CarveRecord      *out_rec
);

/* Process all signature scan results, validate contiguous structures,
 * stream validated payloads to RECOVER\, and populate CarveSummary.
 * Returns FX_OK on success, or negative FX_ERR_* on invalid arguments. */
int carve_candidates(
    EvidenceCtx      *ctx,
    const ScanResult *results,
    WORD              count,
    CarveSummary     *summary
);

/* Map CARVE_* status code to human-readable label. */
const char *carve_status_name(int status);

/* Print formatted carving summary table to stdout. */
void carve_print_summary(const CarveSummary *summary);

#endif /* CARVING_H */
