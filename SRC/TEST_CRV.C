/* =========================================================================
 * FORENSIX - Standalone Unit Test: Module 4 (File Carving & Recovery)
 * File: SRC\TEST_CRV.C
 * Owner: Member 4 (File Carving & Recovery)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "FORENSIC.H"
#include "EVIDENCE.H"
#include "SCANNER.H"
#include "CARVING.H"

static ScanResult   g_hits[MAX_SCAN_RESULTS];
static CarveSummary g_summary;

int main(void)
{
    EvidenceCtx ctx;
    WORD hit_cnt;
    int  rc;
    int  passed;
    int  failed;

    passed = 0;
    failed = 0;
    memset(&ctx, 0, sizeof(EvidenceCtx));

    printf("=== FORENSIX Module 4 Unit Test: CARVING.C ===\n\n");

    rc = ev_open(&ctx, "TESTDATA\\CRVTEST.BIN");
    if (rc != FX_OK) {
        printf("[FAIL] Setup: could not open TESTDATA\\CRVTEST.BIN (rc=%d)\n", rc);
        return 1;
    }

    /* Step 1: Scan with 8086 MASM scanner */
    rc = scan_evidence_signatures(&ctx, g_hits, MAX_SCAN_RESULTS, 1, &hit_cnt);
    if (rc == FX_OK && hit_cnt == 5U) {
        printf("[PASS] T1: MASM scanner found 5 candidates in TESTDATA\\CRVTEST.BIN\n");
        passed++;
    } else {
        printf("[FAIL] T1: MASM scanner rc=%d hit_cnt=%u (expected 5)\n",
               rc, hit_cnt);
        failed++;
    }

    /* Step 2: Run contiguous carving & validation */
    rc = carve_candidates(&ctx, g_hits, hit_cnt, &g_summary);
    carve_print_summary(&g_summary);

    if (rc == FX_OK &&
        g_summary.total_candidates == 5U &&
        g_summary.validated_count == 3U &&
        g_summary.recovered_count == 3U &&
        g_summary.rejected_count == 2U) {
        printf("[PASS] T2: Summary counts exact (5 cand, 3 validated/recovered, 2 rejected)\n");
        passed++;
    } else {
        printf("[FAIL] T2: Unexpected summary counts\n");
        failed++;
    }

    /* Step 3: Verify each individual record status, size, and 8.3 output path */
    /* Record 0: Valid BMP at offset 0 (246 bytes -> RECOVER\REC_0001.BMP) */
    if (g_summary.records[0].start_offset == 0UL &&
        g_summary.records[0].fmt_id == FMT_BMP &&
        g_summary.records[0].stage == STAGE_RECOVERED &&
        g_summary.records[0].carved_size == 246UL &&
        strcmp(g_summary.records[0].out_path, "RECOVER\\REC_0001.BMP") == 0) {
        printf("[PASS] T3: Valid BMP carved -> %s (246 bytes)\n",
               g_summary.records[0].out_path);
        passed++;
    } else {
        printf("[FAIL] T3: Valid BMP record mismatch (size=%lu path=%s)\n",
               g_summary.records[0].carved_size, g_summary.records[0].out_path);
        failed++;
    }

    /* Record 1: Corrupted BMP at offset 512 -> REJECTED (CARVE_INVALID_HDR) */
    if (g_summary.records[1].start_offset == 512UL &&
        g_summary.records[1].fmt_id == FMT_BMP &&
        g_summary.records[1].stage == STAGE_REJECTED &&
        g_summary.records[1].carved_size == 0UL &&
        strcmp(g_summary.records[1].out_path, "CARVE_INVALID_HDR") == 0) {
        printf("[PASS] T4: Corrupted BMP rejected cleanly (CARVE_INVALID_HDR)\n");
        passed++;
    } else {
        printf("[FAIL] T4: Corrupted BMP mismatch (stage=%u reason=%s)\n",
               (unsigned int)g_summary.records[1].stage,
               g_summary.records[1].out_path);
        failed++;
    }

    /* Record 2: Valid JPEG at offset 1024 (138 bytes -> RECOVER\REC_0002.JPG) */
    if (g_summary.records[2].start_offset == 1024UL &&
        g_summary.records[2].fmt_id == FMT_JPG &&
        g_summary.records[2].stage == STAGE_RECOVERED &&
        g_summary.records[2].carved_size == 138UL &&
        strcmp(g_summary.records[2].out_path, "RECOVER\\REC_0002.JPG") == 0) {
        printf("[PASS] T5: Valid JPEG carved -> %s (138 bytes)\n",
               g_summary.records[2].out_path);
        passed++;
    } else {
        printf("[FAIL] T5: Valid JPEG record mismatch (size=%lu path=%s)\n",
               g_summary.records[2].carved_size, g_summary.records[2].out_path);
        failed++;
    }

    /* Record 3: Valid PDF at offset 3900 crossing 4KB boundary (276 bytes -> RECOVER\REC_0003.PDF) */
    if (g_summary.records[3].start_offset == 3900UL &&
        g_summary.records[3].fmt_id == FMT_PDF &&
        g_summary.records[3].stage == STAGE_RECOVERED &&
        g_summary.records[3].carved_size == 276UL &&
        strcmp(g_summary.records[3].out_path, "RECOVER\\REC_0003.PDF") == 0) {
        printf("[PASS] T6: Valid cross-4KB PDF carved -> %s (276 bytes)\n",
               g_summary.records[3].out_path);
        passed++;
    } else {
        printf("[FAIL] T6: Valid PDF record mismatch (size=%lu path=%s)\n",
               g_summary.records[3].carved_size, g_summary.records[3].out_path);
        failed++;
    }

    /* Record 4: Truncated JPEG at offset 5000 -> REJECTED (CARVE_TRUNCATED) */
    if (g_summary.records[4].start_offset == 5000UL &&
        g_summary.records[4].fmt_id == FMT_JPG &&
        g_summary.records[4].stage == STAGE_REJECTED &&
        g_summary.records[4].carved_size == 0UL &&
        strcmp(g_summary.records[4].out_path, "CARVE_TRUNCATED") == 0) {
        printf("[PASS] T7: Truncated JPEG rejected cleanly (CARVE_TRUNCATED)\n");
        passed++;
    } else {
        printf("[FAIL] T7: Truncated JPEG mismatch (stage=%u reason=%s)\n",
               (unsigned int)g_summary.records[4].stage,
               g_summary.records[4].out_path);
        failed++;
    }

    /* T8: Unsupported format (PNG) rejected cleanly as CARVE_UNSUPPORTED */
    {
        ScanResult  png_cand;
        CarveRecord png_rec;
        int         st;

        png_cand.offset = 0UL;
        png_cand.fmt_id = FMT_PNG;
        png_cand.stage  = STAGE_SIG_DETECTED;
        st = carve_single_candidate(&ctx, &png_cand, 99U, &png_rec);
        if (st == CARVE_UNSUPPORTED && png_rec.stage == STAGE_REJECTED) {
            printf("[PASS] T8: Unsupported PNG candidate returned CARVE_UNSUPPORTED\n");
            passed++;
        } else {
            printf("[FAIL] T8: PNG candidate returned %d\n", st);
            failed++;
        }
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
