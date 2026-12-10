/* =========================================================================
 * FORENSIX - Standalone Unit Test: Module 3 (8086 MASM Signature Scanner)
 * File: SRC\TEST_SIG.C
 * Owner: Member 3 (8086 MASM Signature Scanner)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "FORENSIC.H"
#include "ASMAPI.H"
#include "EVIDENCE.H"
#include "SCANNER.H"

static ScanResult g_asm_hits[MAX_SCAN_RESULTS];
static ScanResult g_c_hits[MAX_SCAN_RESULTS];
static BYTE       g_zeros[64];

typedef struct {
    DWORD offset;
    BYTE  fmt_id;
} ExpectedHit;

static ExpectedHit g_expected[7] = {
    { 0UL,    FMT_BMP },
    { 512UL,  FMT_JPG },
    { 2048UL, FMT_ZIP },
    { 4092UL, FMT_PNG },
    { 6000UL, FMT_JPG },
    { 6100UL, FMT_JPG },
    { 8190UL, FMT_PDF }
};

int main(void)
{
    EvidenceCtx ctx;
    BYTE  buf[16];
    BYTE  sig3[3];
    BYTE  sig1[1];
    BYTE  cmp_a[4];
    BYTE  cmp_b[4];
    BYTE  cmp_c[4];
    WORD  asm_cnt;
    WORD  c_cnt;
    WORD  i;
    int   rc;
    int   ok;
    int   passed;
    int   failed;

    passed = 0;
    failed = 0;
    memset(&ctx, 0, sizeof(EvidenceCtx));
    memset(g_zeros, 0, sizeof(g_zeros));

    printf("=== FORENSIX Module 3 Unit Test: SCANNER.ASM + BITOPS.ASM + SIGSCAN.C ===\n\n");

    /* -------------------------------------------------------------------
     * T1: Direct _asm_find_signature boundary & negative checks
     * ------------------------------------------------------------------- */
    memset(buf, 0xAA, sizeof(buf));
    buf[0] = 0x11; buf[1] = 0x22; buf[2] = 0x33;
    buf[13] = 0xDE; buf[14] = 0xAD; buf[15] = 0xBE;

    sig3[0] = 0x11; sig3[1] = 0x22; sig3[2] = 0x33;
    sig1[0] = 0xBE;

    ok = 1;
    if (asm_find_signature(NULL, 16U, sig3, 3U) != -1) ok = 0;
    if (asm_find_signature(buf, 16U, NULL, 3U) != -1) ok = 0;
    if (asm_find_signature(buf, 0U, sig3, 3U) != -1) ok = 0;
    if (asm_find_signature(buf, 16U, sig3, 0U) != -1) ok = 0;
    if (asm_find_signature(buf, 2U, sig3, 3U) != -1) ok = 0;
    if (asm_find_signature(buf, 32768U, sig3, 3U) != -1) ok = 0;
    if (asm_find_signature(buf, 16U, sig3, 3U) != 0) ok = 0;

    sig3[0] = 0xDE; sig3[1] = 0xAD; sig3[2] = 0xBE;
    if (asm_find_signature(buf, 16U, sig3, 3U) != 13) ok = 0;
    if (asm_find_signature(buf, 16U, sig1, 1U) != 15) ok = 0;

    if (ok) {
        printf("[PASS] T1: asm_find_signature() boundary & guard checks (NULL/0/32768/idx0/end)\n");
        passed++;
    } else {
        printf("[FAIL] T1: asm_find_signature() boundary check failed\n");
        failed++;
    }

    /* -------------------------------------------------------------------
     * T2: Direct unit tests for all ASM\BITOPS.ASM routines
     * ------------------------------------------------------------------- */
    cmp_a[0] = 0x10; cmp_a[1] = 0x20; cmp_a[2] = 0x30; cmp_a[3] = 0x40;
    cmp_b[0] = 0x10; cmp_b[1] = 0x20; cmp_b[2] = 0x30; cmp_b[3] = 0x40;
    cmp_c[0] = 0x10; cmp_c[1] = 0x20; cmp_c[2] = 0xFF; cmp_c[3] = 0x40;

    ok = 1;
    if (asm_swap16(0x1234U) != 0x3412U) ok = 0;
    if (asm_swap16(0x00FFU) != 0xFF00U) ok = 0;
    if (asm_popcount16(0x0000U) != 0U) ok = 0;
    if (asm_popcount16(0xFFFFU) != 16U) ok = 0;
    if (asm_popcount16(0xA55AU) != 8U) ok = 0;
    if (asm_memcmp(cmp_a, cmp_b, 4U) != 0) ok = 0;
    if (asm_memcmp(cmp_a, cmp_c, 4U) >= 0) ok = 0;
    if (asm_memcmp(cmp_c, cmp_a, 4U) <= 0) ok = 0;
    if (asm_memcmp(cmp_a, cmp_c, 0U) != 0) ok = 0;

    if (ok) {
        printf("[PASS] T2: BITOPS.ASM (asm_swap16, asm_popcount16, asm_memcmp) all OK\n");
        passed++;
    } else {
        printf("[FAIL] T2: BITOPS.ASM check failed\n");
        failed++;
    }

    /* -------------------------------------------------------------------
     * T3: Full chunked MASM scan of TESTDATA\SIGTEST.BIN (7 expected hits)
     * ------------------------------------------------------------------- */
    rc = ev_open(&ctx, "TESTDATA\\SIGTEST.BIN");
    if (rc != FX_OK) {
        printf("[FAIL] Setup: could not open TESTDATA\\SIGTEST.BIN (rc=%d)\n", rc);
        return 1;
    }

    rc = scan_evidence_signatures(&ctx, g_asm_hits, MAX_SCAN_RESULTS, 1, &asm_cnt);
    ok = (rc == FX_OK && asm_cnt == 7U) ? 1 : 0;
    if (ok) {
        for (i = 0U; i < 7U; i++) {
            if (g_asm_hits[i].offset != g_expected[i].offset ||
                g_asm_hits[i].fmt_id != g_expected[i].fmt_id ||
                g_asm_hits[i].stage  != STAGE_SIG_DETECTED) {
                ok = 0;
                break;
            }
        }
    }

    if (ok) {
        printf("[PASS] T3: MASM chunked scan detected all 7 signatures (0 dupes, cross-4KB & 8KB OK)\n");
        sig_print_results(g_asm_hits, asm_cnt, 1);
        passed++;
    } else {
        printf("[FAIL] T3: MASM scan rc=%d count=%u (expected 7)\n", rc, asm_cnt);
        sig_print_results(g_asm_hits, asm_cnt, 1);
        failed++;
    }

    /* -------------------------------------------------------------------
     * T4: C reference scan vs. MASM scan bit-for-bit parity
     * ------------------------------------------------------------------- */
    rc = scan_evidence_signatures(&ctx, g_c_hits, MAX_SCAN_RESULTS, 0, &c_cnt);
    ok = (rc == FX_OK && c_cnt == asm_cnt) ? 1 : 0;
    if (ok) {
        for (i = 0U; i < asm_cnt; i++) {
            if (g_c_hits[i].offset != g_asm_hits[i].offset ||
                g_c_hits[i].fmt_id != g_asm_hits[i].fmt_id ||
                g_c_hits[i].stage  != g_asm_hits[i].stage) {
                ok = 0;
                break;
            }
        }
    }

    if (ok) {
        printf("[PASS] T4: C reference vs. 8086 MASM 100%% parity (%u/%u identical hits)\n",
               c_cnt, asm_cnt);
        passed++;
    } else {
        printf("[FAIL] T4: C vs. MASM mismatch (c_cnt=%u, asm_cnt=%u)\n",
               c_cnt, asm_cnt);
        failed++;
    }

    ev_close(&ctx);

    /* -------------------------------------------------------------------
     * T5: Empty file & all-0x00 buffer return 0 hits cleanly
     * ------------------------------------------------------------------- */
    rc = ev_open(&ctx, "TESTDATA\\EMPTY.BIN");
    asm_cnt = 99U;
    c_cnt = 99U;
    ok = 1;
    if (rc != FX_OK) ok = 0;
    if (scan_evidence_signatures(&ctx, g_asm_hits, MAX_SCAN_RESULTS, 1, &asm_cnt) != FX_OK) ok = 0;
    if (scan_evidence_signatures(&ctx, g_c_hits, MAX_SCAN_RESULTS, 0, &c_cnt) != FX_OK) ok = 0;
    if (asm_cnt != 0U || c_cnt != 0U) ok = 0;
    ev_close(&ctx);

    sig3[0] = 0xFF; sig3[1] = 0xD8; sig3[2] = 0xFF;
    if (asm_find_signature(g_zeros, 64U, sig3, 3U) != -1) ok = 0;
    if (c_find_signature(g_zeros, 64U, sig3, 3U) != -1) ok = 0;

    if (ok) {
        printf("[PASS] T5: Empty file (0 bytes) and all-0x00 buffer returned 0 hits cleanly\n");
        passed++;
    } else {
        printf("[FAIL] T5: Empty/zero-buffer check failed\n");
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
