/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\MENU.H
 * Owner: Member 1 (Project Lead & Integration)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: 80x25 text-based DOS menu controller and master session state.
 * ========================================================================= */

#ifndef MENU_H
#define MENU_H

#include "FORENSIC.H"
#include "EVIDENCE.H"
#include "HEXVIEW.H"
#include "SCANNER.H"
#include "CARVING.H"
#include "INTEGRTY.H"
#include "FAT.H"
#include "REPORTER.H"

#define SESSION_MAX_FAT_ENTS 32U

/* Master session state (allocated statically in MAIN.C, never on stack) */
typedef struct {
    EvidenceCtx  ev;

    int          has_scan;
    int          scan_used_asm;
    WORD         scan_count;
    ScanResult   scan_results[MAX_SCAN_RESULTS];

    int          has_carve;
    CarveSummary carve_summary;

    int          has_crc;
    int          crc_used_asm;
    WORD         ev_crc16;
    int          has_crc_cmp;
    char         cmp_label[MAX_PATH_LEN];
    WORD         cmp_crc16;

    int          has_fat;
    int          fat_valid;
    FatBpb       fat_bpb;
    FatSummary   fat_summary;
    FatDirEntry  fat_entries[SESSION_MAX_FAT_ENTS];
    WORD         fat_entry_count;

    char         warning_note[80];
} ForensixSession;

/* Zero-initialize the full session state. */
void menu_session_init(ForensixSession *session);

/* Reset all cached analysis outputs (called on open/close evidence). */
void menu_session_reset_results(ForensixSession *session);

/* Run the main 8-option DOS text menu loop until Exit (Option 8) or EOF. */
void menu_run_loop(ForensixSession *session);

#endif /* MENU_H */
