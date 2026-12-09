/* =========================================================================
 * FORENSIX - Standalone Unit Test: Module 1 (Evidence Manager)
 * File: SRC\TEST_EV.C
 * Owner: Member 2 (Evidence Manager & Hex Analyzer)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "FORENSIC.H"
#include "EVIDENCE.H"

static BYTE g_buf[CHUNK_SIZE];

static BYTE expected_byte(DWORD idx)
{
    return (BYTE)(((idx * 37UL) + ((idx >> 8) * 13UL) + 0x5AUL) & 0xFFUL);
}

static int verify_pattern(const BYTE *buf, DWORD start_off, WORD count)
{
    WORD i;
    BYTE exp;

    for (i = 0U; i < count; i++) {
        exp = expected_byte(start_off + (DWORD)i);
        if (buf[i] != exp) {
            printf("  [FAIL] Mismatch at offset %lu: got 0x%02X, exp 0x%02X\n",
                   start_off + (DWORD)i, (unsigned int)buf[i], (unsigned int)exp);
            return 0;
        }
    }
    return 1;
}

int main(void)
{
    EvidenceCtx ctx;
    int  rc;
    int  passed;
    int  failed;
    WORD nread;

    passed = 0;
    failed = 0;
    memset(&ctx, 0, sizeof(EvidenceCtx));

    printf("=== FORENSIX Module 1 Unit Test: EVIDENCE.C ===\n\n");

    /* Test 1: Open 10,000-byte patterned file */
    rc = ev_open(&ctx, "TESTDATA\\EVTEST.BIN");
    if (rc == FX_OK && ev_is_open(&ctx) && ev_get_size(&ctx) == 10000UL) {
        printf("[PASS] T1: Open TESTDATA\\EVTEST.BIN (size=%lu bytes)\n",
               ev_get_size(&ctx));
        ev_print_metadata(&ctx);
        passed++;
    } else {
        printf("[FAIL] T1: Open TESTDATA\\EVTEST.BIN rc=%d size=%lu\n",
               rc, ev_get_size(&ctx));
        failed++;
    }

    /* Test 2a: Read chunk 0 (offset=0, count=4096) */
    nread = ev_read_chunk(&ctx, 0UL, g_buf, CHUNK_SIZE);
    if (nread == 4096U && verify_pattern(g_buf, 0UL, nread)) {
        printf("[PASS] T2a: Chunk 0 (off=0, req=4096, got=%u) pattern OK\n",
               nread);
        passed++;
    } else {
        printf("[FAIL] T2a: Chunk 0 got=%u\n", nread);
        failed++;
    }

    /* Test 2b: Mid-file read across 4KB boundary (offset=4090, count=16) */
    nread = ev_read_chunk(&ctx, 4090UL, g_buf, 16U);
    if (nread == 16U && verify_pattern(g_buf, 4090UL, nread)) {
        printf("[PASS] T2b: Mid-file (off=4090, req=16, got=%u) pattern OK\n",
               nread);
        passed++;
    } else {
        printf("[FAIL] T2b: Mid-file got=%u\n", nread);
        failed++;
    }

    /* Test 2c: Final partial chunk (offset=8192, count=4096 -> 1808 bytes) */
    nread = ev_read_chunk(&ctx, 8192UL, g_buf, CHUNK_SIZE);
    if (nread == 1808U && verify_pattern(g_buf, 8192UL, nread)) {
        printf("[PASS] T2c: Final partial (off=8192, req=4096, got=%u) pattern OK\n",
               nread);
        passed++;
    } else {
        printf("[FAIL] T2c: Final partial got=%u (expected 1808)\n", nread);
        failed++;
    }

    /* Test 3: Read at EOF (offset=10000) and past EOF (offset=15000) */
    nread = ev_read_chunk(&ctx, 10000UL, g_buf, CHUNK_SIZE);
    if (nread == 0U && ev_read_chunk(&ctx, 15000UL, g_buf, 64U) == 0U) {
        printf("[PASS] T3: Read at/past EOF (off=10000 & 15000) -> 0 bytes\n");
        passed++;
    } else {
        printf("[FAIL] T3: Read at EOF returned %u\n", nread);
        failed++;
    }

    ev_close(&ctx);
    if (!ev_is_open(&ctx) && ev_get_size(&ctx) == 0UL) {
        printf("[PASS] T3b: ev_close() zeroed EvidenceCtx cleanly\n");
        passed++;
    } else {
        printf("[FAIL] T3b: ev_close() left dirty state\n");
        failed++;
    }

    /* Test 4: Open 0-byte empty file and read safely */
    rc = ev_open(&ctx, "TESTDATA\\EMPTY.BIN");
    nread = ev_read_chunk(&ctx, 0UL, g_buf, CHUNK_SIZE);
    if (rc == FX_OK && ev_get_size(&ctx) == 0UL && nread == 0U) {
        printf("[PASS] T4: Empty file TESTDATA\\EMPTY.BIN (size=0, read=0)\n");
        passed++;
    } else {
        printf("[FAIL] T4: Empty file rc=%d size=%lu read=%u\n",
               rc, ev_get_size(&ctx), nread);
        failed++;
    }
    ev_close(&ctx);

    /* Test 5: Missing file and invalid path arguments */
    rc = ev_open(&ctx, "TESTDATA\\NOFILE.BIN");
    if (rc == FX_ERR_OPEN && !ev_is_open(&ctx) &&
        ev_open(&ctx, NULL) == FX_ERR_ARG &&
        ev_open(&ctx, "") == FX_ERR_ARG) {
        printf("[PASS] T5: Missing file (rc=%d) and NULL/empty paths rejected\n",
               rc);
        passed++;
    } else {
        printf("[FAIL] T5: Unexpected error handling rc=%d\n", rc);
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
