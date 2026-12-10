/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\REPORTER.H
 * Owner: Member 1 (Project Lead & Integration)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Factual plain-text forensic report generator writing to REPORTS\.
 *          Uses lightweight const pointers (no duplicated large arrays in
 *          DGROUP) to preserve 16-bit SMALL model memory headroom.
 * ========================================================================= */

#ifndef REPORTER_H
#define REPORTER_H

#include "FORENSIC.H"
#include "EVIDENCE.H"
#include "SCANNER.H"
#include "CARVING.H"
#include "INTEGRTY.H"
#include "FAT.H"

#define RPT_DEFAULT_PATH "REPORTS\\REPORT01.TXT"

/* Lightweight pointer-based bundle referencing active session outputs */
typedef struct {
    const EvidenceCtx  *ev;

    int                 has_scan;
    int                 scan_used_asm;
    const ScanResult   *scan_results;
    WORD                scan_count;

    int                 has_carve;
    const CarveSummary *carve_summary;

    int                 has_crc;
    int                 crc_used_asm;
    WORD                ev_crc16;
    int                 has_crc_cmp;
    const char         *cmp_label;
    WORD                cmp_crc16;

    int                 has_fat;
    int                 fat_valid;
    const FatBpb       *fat_bpb;
    const FatSummary   *fat_summary;
    const FatDirEntry  *fat_entries;
    WORD                fat_entry_count;

    const char         *warning_note;
} ReportBundle;

/* Zero-initialize a ReportBundle and bind it to an EvidenceCtx. */
void rpt_init_bundle(ReportBundle *bundle, const EvidenceCtx *ev);

/* Write a structured plain-text forensic report to 'out_path' (must be
 * under REPORTS\ in DOS 8.3 format). Uses only actual recorded results.
 * Returns FX_OK on success, or negative FX_ERR_* on failure. */
int rpt_generate_file(const ReportBundle *bundle, const char *out_path);

#endif /* REPORTER_H */
