/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\HEXVIEW.H
 * Owner: Member 2 (Evidence Manager & Hex Analyzer)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: 80-column hexadecimal/ASCII viewer and chunked byte search.
 * ========================================================================= */

#ifndef HEXVIEW_H
#define HEXVIEW_H

#include "FORENSIC.H"
#include "EVIDENCE.H"

/* 16 rows x 16 bytes = 256 bytes per screen page (fits 80x25 DOS console) */
#define HEX_PAGE_SIZE      256U
#define HEX_ROW_BYTES      16U
#define HEX_MAX_SEARCH_PAT 16U

/* Display 'num_bytes' starting at 32-bit 'start_offset' in 80-column safe
 * format (8-digit hex offset, 16 hex bytes, 16-char ASCII column, <= 79 cols).
 * Returns FX_OK on success, or negative FX_ERR_* code on error. */
int hex_dump_range(EvidenceCtx *ctx, DWORD start_offset, WORD num_bytes);

/* Chunked byte-sequence search starting at 'start_offset' with sliding
 * overlap across CHUNK_SIZE (4096-byte) reads.
 * Returns:
 *   1         -> match found (*found_offset populated)
 *   0         -> not found
 *   FX_ERR_*  -> invalid arguments or evidence not open */
int hex_search_bytes(
    EvidenceCtx *ctx,
    DWORD        start_offset,
    const BYTE  *pattern,
    WORD         pat_len,
    DWORD       *found_offset
);

/* Interactive 80x25 DOS text-mode hex pager:
 * Next (+256), Prev (-256), Goto offset (hex/dec), Search hex bytes, Quit. */
void hex_interactive_viewer(EvidenceCtx *ctx);

#endif /* HEXVIEW_H */
