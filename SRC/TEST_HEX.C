/* =========================================================================
 * FORENSIX - Standalone Non-Interactive Unit Test: Module 2 (Hex Analyzer)
 * File: SRC\TEST_HEX.C
 * Owner: Member 2 (Evidence Manager & Hex Analyzer)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "FORENSIC.H"
#include "EVIDENCE.H"
#include "HEXVIEW.H"

static BYTE evtest_byte(DWORD idx)
{
    return (BYTE)(((idx * 37UL) + ((idx >> 8) * 13UL) + 0x5AUL) & 0xFFUL);
}

static void fill_pattern_at(BYTE *dst, DWORD start_idx, WORD len)
{
    WORD i;
    for (i = 0U; i < len; i++) {
        dst[i] = evtest_byte(start_idx + (DWORD)i);
    }
}

int main(void)
{
    EvidenceCtx ctx;
    BYTE  pat_c0[6];
    BYTE  pat_cross[8];
    BYTE  pat_absent[8];
    DWORD found_off;
    int   rc;
    int   passed;
    int   failed;

    passed = 0;
    failed = 0;
    memset(&ctx, 0, sizeof(EvidenceCtx));

    printf("=== FORENSIX Module 2 Unit Test: HEXVIEW.C ===\n\n");

    /* Open 10,000-byte patterned fixture */
    rc = ev_open(&ctx, "TESTDATA\\EVTEST.BIN");
    if (rc != FX_OK) {
        printf("[FAIL] Setup: could not open TESTDATA\\EVTEST.BIN (rc=%d)\n", rc);
        return 1;
    }

    /* T1: hex_dump_range at offset 0 (32 bytes = 2 full rows) */
    printf("--- T1a: Dump offset 0x00000000 (32 bytes) ---\n");
    rc = hex_dump_range(&ctx, 0UL, 32U);
    if (rc == FX_OK) {
        printf("[PASS] T1a: hex_dump_range(0, 32) returned FX_OK\n\n");
        passed++;
    } else {
        printf("[FAIL] T1a: hex_dump_range(0, 32) rc=%d\n\n", rc);
        failed++;
    }

    /* T1b: hex_dump_range at partial EOF slice (offset 9990, len 10) */
    printf("--- T1b: Dump partial EOF offset 9990 (10 bytes) ---\n");
    rc = hex_dump_range(&ctx, 9990UL, 10U);
    if (rc == FX_OK) {
        printf("[PASS] T1b: hex_dump_range(9990, 10) returned FX_OK\n\n");
        passed++;
    } else {
        printf("[FAIL] T1b: hex_dump_range(9990, 10) rc=%d\n\n", rc);
        failed++;
    }

    /* T2a: hex_search_bytes inside chunk 0 (offset 100, 6 bytes) */
    fill_pattern_at(pat_c0, 100UL, 6U);
    found_off = 0UL;
    rc = hex_search_bytes(&ctx, 0UL, pat_c0, 6U, &found_off);
    if (rc == 1 && found_off == 100UL) {
        printf("[PASS] T2a: Chunk-0 search found at %lu (0x%08lX)\n",
               found_off, found_off);
        passed++;
    } else {
        printf("[FAIL] T2a: Chunk-0 search rc=%d found=%lu (exp 100)\n",
               rc, found_off);
        failed++;
    }

    /* T2b: hex_search_bytes crossing 4096-byte boundary (offset 4092, 8 bytes) */
    fill_pattern_at(pat_cross, 4092UL, 8U);
    found_off = 0UL;
    rc = hex_search_bytes(&ctx, 0UL, pat_cross, 8U, &found_off);
    if (rc == 1 && found_off == 4092UL) {
        printf("[PASS] T2b: Cross-4KB boundary search found at %lu (0x%08lX)\n",
               found_off, found_off);
        passed++;
    } else {
        printf("[FAIL] T2b: Cross-4KB search rc=%d found=%lu (exp 4092)\n",
               rc, found_off);
        failed++;
    }

    /* T2c: hex_search_bytes for absent pattern */
    pat_absent[0] = 0xDE; pat_absent[1] = 0xAD;
    pat_absent[2] = 0xBE; pat_absent[3] = 0xEF;
    pat_absent[4] = 0x11; pat_absent[5] = 0x22;
    pat_absent[6] = 0x33; pat_absent[7] = 0x44;
    rc = hex_search_bytes(&ctx, 0UL, pat_absent, 8U, &found_off);
    if (rc == 0) {
        printf("[PASS] T2c: Absent byte sequence returned 0 (not found)\n");
        passed++;
    } else {
        printf("[FAIL] T2c: Absent byte sequence returned rc=%d\n", rc);
        failed++;
    }

    /* T3a: Invalid arguments on open context */
    if (hex_dump_range(&ctx, 0UL, 0U) == FX_ERR_ARG &&
        hex_search_bytes(&ctx, 0UL, NULL, 4U, &found_off) == FX_ERR_ARG &&
        hex_search_bytes(&ctx, 0UL, pat_c0, 0U, &found_off) == FX_ERR_ARG &&
        hex_search_bytes(&ctx, 0UL, pat_c0, 17U, &found_off) == FX_ERR_ARG &&
        hex_search_bytes(&ctx, 0UL, pat_c0, 4U, NULL) == FX_ERR_ARG) {
        printf("[PASS] T3a: NULL/zero/oversize arguments rejected cleanly\n");
        passed++;
    } else {
        printf("[FAIL] T3a: Invalid argument check failed\n");
        failed++;
    }

    ev_close(&ctx);

    /* T3b: Closed EvidenceCtx handling */
    if (hex_dump_range(&ctx, 0UL, 16U) == FX_ERR_NOT_LOAD &&
        hex_search_bytes(&ctx, 0UL, pat_c0, 6U, &found_off) == FX_ERR_NOT_LOAD &&
        hex_dump_range(NULL, 0UL, 16U) == FX_ERR_NOT_LOAD) {
        printf("[PASS] T3b: Closed & NULL EvidenceCtx rejected (FX_ERR_NOT_LOAD)\n");
        passed++;
    } else {
        printf("[FAIL] T3b: Closed EvidenceCtx check failed\n");
        failed++;
    }

    /* T3c: Empty 0-byte file handling */
    rc = ev_open(&ctx, "TESTDATA\\EMPTY.BIN");
    if (rc == FX_OK &&
        hex_dump_range(&ctx, 0UL, 16U) == FX_ERR_EOF &&
        hex_search_bytes(&ctx, 0UL, pat_c0, 6U, &found_off) == 0) {
        printf("[PASS] T3c: Empty file (0 bytes) handled safely (EOF / not-found)\n");
        passed++;
    } else {
        printf("[FAIL] T3c: Empty file handling failed (open rc=%d)\n", rc);
        failed++;
    }
    ev_close(&ctx);

    printf("\nSUMMARY: %d passed, %d failed\n", passed, failed);
    if (failed == 0) {
        printf("STATUS: PASS\n");
        return 0;
    }

    printf("STATUS: FAIL\n");
    return 1;
}
