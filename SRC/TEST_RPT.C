/* =========================================================================
 * FORENSIX - Standalone Integration Test: Module 7 (Forensic Report Generator)
 * File: SRC\TEST_RPT.C
 * Owner: Member 1 (Project Lead & Integration)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "FORENSIC.H"
#include "EVIDENCE.H"
#include "SCANNER.H"
#include "CARVING.H"
#include "INTEGRTY.H"
#include "FAT.H"
#include "REPORTER.H"

static ScanResult   g_hits[MAX_SCAN_RESULTS];
static CarveSummary g_carve;
static FatDirEntry  g_fat_ents[16];

static int file_contains(const char *path, const char *needle)
{
    FILE *fp;
    char  line[160];
    int   found;

    fp = fopen(path, "r");
    if (fp == NULL) {
        return 0;
    }

    found = 0;
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        if (strstr(line, needle) != NULL) {
            found = 1;
            break;
        }
    }

    fclose(fp);
    return found;
}

int main(void)
{
    EvidenceCtx  ctx;
    ReportBundle bnd;
    FatBpb       bpb;
    FatSummary   fsum;
    WORD         hit_cnt;
    WORD         fat_cnt;
    WORD         crc_val;
    int          rc;
    int          passed;
    int          failed;

    passed = 0;
    failed = 0;
    memset(&ctx, 0, sizeof(EvidenceCtx));

    printf("=== FORENSIX Module 7 Integration Test: REPORTER.C ===\n\n");

    /* -------------------------------------------------------------------
     * T1: Full Pipeline Report on TESTDATA\CRVTEST.BIN -> REPORTS\RPT_CRV.TXT
     * ------------------------------------------------------------------- */
    rc = ev_open(&ctx, "TESTDATA\\CRVTEST.BIN");
    if (rc != FX_OK) {
        printf("[FAIL] Setup: could not open TESTDATA\\CRVTEST.BIN\n");
        return 1;
    }

    rpt_init_bundle(&bnd, &ctx);

    if (scan_evidence_signatures(&ctx, g_hits, MAX_SCAN_RESULTS, 1, &hit_cnt) == FX_OK) {
        bnd.has_scan      = 1;
        bnd.scan_used_asm = 1;
        bnd.scan_results  = g_hits;
        bnd.scan_count    = hit_cnt;
    }

    if (carve_candidates(&ctx, g_hits, hit_cnt, &g_carve) == FX_OK) {
        bnd.has_carve     = 1;
        bnd.carve_summary = &g_carve;
    }

    if (crc16_evidence(&ctx, &crc_val, 1) == FX_OK) {
        bnd.has_crc      = 1;
        bnd.crc_used_asm = 1;
        bnd.ev_crc16     = crc_val;
    }

    bnd.has_fat   = 1;
    bnd.fat_valid = (fat_parse_bpb(&ctx, &bpb) == FX_OK) ? 1 : 0;
    bnd.warning_note = "CRVTEST.BIN is a raw carving fixture (non-FAT image).";

    rc = rpt_generate_file(&bnd, "REPORTS\\RPT_CRV.TXT");
    if (rc == FX_OK &&
        file_contains("REPORTS\\RPT_CRV.TXT", "TESTDATA\\CRVTEST.BIN") &&
        file_contains("REPORTS\\RPT_CRV.TXT", "6000 bytes") &&
        file_contains("REPORTS\\RPT_CRV.TXT", "RECOVER\\REC_0001.BMP") &&
        file_contains("REPORTS\\RPT_CRV.TXT", "CARVE_TRUNCATED") &&
        file_contains("REPORTS\\RPT_CRV.TXT", "0x400C") &&
        file_contains("REPORTS\\RPT_CRV.TXT", "Not a valid FAT12/FAT16 image")) {
        printf("[PASS] T1: REPORTS\\RPT_CRV.TXT generated & verified (ev CRC=0x%04X, 5 hits, 3 carved)\n",
               (unsigned int)crc_val);
        passed++;
    } else {
        printf("[FAIL] T1: RPT_CRV.TXT generation/verification failed (rc=%d)\n", rc);
        failed++;
    }
    ev_close(&ctx);

    /* -------------------------------------------------------------------
     * T2: FAT12 Report on TESTDATA\FAT12.IMG -> REPORTS\RPT_FAT.TXT
     *     (Scan & Carve intentionally NOT executed)
     * ------------------------------------------------------------------- */
    rc = ev_open(&ctx, "TESTDATA\\FAT12.IMG");
    if (rc != FX_OK) {
        printf("[FAIL] Setup: could not open TESTDATA\\FAT12.IMG\n");
        return 1;
    }

    rpt_init_bundle(&bnd, &ctx);

    if (crc16_evidence(&ctx, &crc_val, 1) == FX_OK) {
        bnd.has_crc      = 1;
        bnd.crc_used_asm = 1;
        bnd.ev_crc16     = crc_val;
    }

    bnd.has_fat = 1;
    if (fat_parse_bpb(&ctx, &bpb) == FX_OK &&
        fat_scan_root_dir(&ctx, &bpb, g_fat_ents, 16U, &fat_cnt, &fsum) == FX_OK) {
        bnd.fat_valid       = 1;
        bnd.fat_bpb         = &bpb;
        bnd.fat_summary     = &fsum;
        bnd.fat_entries     = g_fat_ents;
        bnd.fat_entry_count = fat_cnt;
    }

    rc = rpt_generate_file(&bnd, "REPORTS\\RPT_FAT.TXT");
    if (rc == FX_OK &&
        file_contains("REPORTS\\RPT_FAT.TXT", "TESTDATA\\FAT12.IMG") &&
        file_contains("REPORTS\\RPT_FAT.TXT", "Not executed in this session.") &&
        file_contains("REPORTS\\RPT_FAT.TXT", "FAT12") &&
        file_contains("REPORTS\\RPT_FAT.TXT", "195") &&
        file_contains("REPORTS\\RPT_FAT.TXT", "?ELETED1.DAT") &&
        file_contains("REPORTS\\RPT_FAT.TXT", "?VERWRT.BIN")) {
        printf("[PASS] T2: REPORTS\\RPT_FAT.TXT generated & verified (FAT12 CRC=0x%04X, scan/carve unexecuted)\n",
               (unsigned int)crc_val);
        passed++;
    } else {
        printf("[FAIL] T2: RPT_FAT.TXT generation/verification failed (rc=%d)\n", rc);
        failed++;
    }

    /* -------------------------------------------------------------------
     * T3: Error handling (NULL bundle, closed ctx, outside REPORTS\, bad dir)
     * ------------------------------------------------------------------- */
    rc = 1;
    if (rpt_generate_file(NULL, "REPORTS\\BAD.TXT") != FX_ERR_ARG) rc = 0;
    if (rpt_generate_file(&bnd, "TESTDATA\\BAD.TXT") != FX_ERR_ARG) rc = 0;
    if (rpt_generate_file(&bnd, "REPORTS\\NODIR\\BAD.TXT") != FX_ERR_OPEN) rc = 0;

    ev_close(&ctx);
    if (rpt_generate_file(&bnd, "REPORTS\\CLOSED.TXT") != FX_ERR_NOT_LOAD) rc = 0;

    if (rc) {
        printf("[PASS] T3: NULL bundle, closed ctx, non-REPORTS path, and missing subdir rejected cleanly\n");
        passed++;
    } else {
        printf("[FAIL] T3: Error handling check failed\n");
        failed++;
    }

    printf("\nSUMMARY: %d passed, %d failed\n", passed, failed);
    if (failed == 0) {
        printf("STATUS: PASS\n");
        return 0;
    }

    printf("STATUS: FAIL\n");
    return 1;
}
