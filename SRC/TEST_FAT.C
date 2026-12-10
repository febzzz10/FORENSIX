/* =========================================================================
 * FORENSIX - Standalone Unit Test: Module 6 (FAT12/FAT16 Analyzer)
 * File: SRC\TEST_FAT.C
 * Owner: Member 6 (FAT12/16 Analyzer, QA & Docs)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "FORENSIC.H"
#include "EVIDENCE.H"
#include "FAT.H"

static FatDirEntry g_ents[16];

int main(void)
{
    EvidenceCtx ctx;
    FatBpb      bpb;
    FatSummary  sum;
    WORD        cnt;
    WORD        v2, v3, v4, v5, v6;
    int         rc;
    int         passed;
    int         failed;

    passed = 0;
    failed = 0;
    memset(&ctx, 0, sizeof(EvidenceCtx));

    printf("=== FORENSIX Module 6 Unit Test: FAT16.C ===\n\n");

    /* -------------------------------------------------------------------
     * T1: TESTDATA\FAT12.IMG BPB + even/odd FAT12 chain + root dir
     * ------------------------------------------------------------------- */
    rc = ev_open(&ctx, "TESTDATA\\FAT12.IMG");
    if (rc != FX_OK) {
        printf("[FAIL] Setup: could not open TESTDATA\\FAT12.IMG (rc=%d)\n", rc);
        return 1;
    }

    rc = fat_parse_bpb(&ctx, &bpb);
    if (rc == FX_OK &&
        bpb.fat_type == FAT_TYPE_12 &&
        bpb.bytes_per_sector == 512U &&
        bpb.sectors_per_cluster == 1U &&
        bpb.reserved_sectors == 1U &&
        bpb.num_fats == 2U &&
        bpb.root_entries == 32U &&
        bpb.sectors_per_fat == 1U &&
        bpb.total_sectors == 200UL &&
        bpb.first_data_sector == 5UL &&
        bpb.cluster_count == 195UL) {
        printf("[PASS] T1a: FAT12.IMG BPB geometry exact (195 clusters -> FAT12)\n");
        fat_print_bpb(&bpb);
        passed++;
    } else {
        printf("[FAIL] T1a: FAT12.IMG BPB mismatch (rc=%d type=%d clus=%lu)\n",
               rc, bpb.fat_type, bpb.cluster_count);
        failed++;
    }

    v2 = v3 = v4 = v5 = v6 = 0U;
    if (fat_read_entry(&ctx, &bpb, 2U, &v2) == FX_OK &&
        fat_read_entry(&ctx, &bpb, 3U, &v3) == FX_OK &&
        fat_read_entry(&ctx, &bpb, 4U, &v4) == FX_OK &&
        fat_read_entry(&ctx, &bpb, 5U, &v5) == FX_OK &&
        fat_read_entry(&ctx, &bpb, 6U, &v6) == FX_OK &&
        v2 == 0x003U && v3 == 0x004U && v4 == 0xFFFU &&
        v5 == 0x000U && v6 == 0xFFFU) {
        printf("[PASS] T1b: FAT12 12-bit even/odd chain OK (2->%03X, 3->%03X, 4->%03X, 5->%03X, 6->%03X)\n",
               v2, v3, v4, v5, v6);
        passed++;
    } else {
        printf("[FAIL] T1b: FAT12 chain mismatch (2->%03X, 3->%03X, 4->%03X, 5->%03X, 6->%03X)\n",
               v2, v3, v4, v5, v6);
        failed++;
    }

    rc = fat_scan_root_dir(&ctx, &bpb, g_ents, 16U, &cnt, &sum);
    fat_print_entries(g_ents, cnt);
    if (rc == FX_OK && cnt == 4U &&
        sum.active_entries == 2U &&
        sum.deleted_candidates == 2U &&
        sum.deleted_free_start == 1U &&
        strcmp(g_ents[0].name, "ACTIVE.TXT") == 0 && g_ents[0].is_deleted == 0 &&
        strcmp(g_ents[1].name, "?ELETED1.DAT") == 0 && g_ents[1].is_deleted == 1 &&
        g_ents[1].clus_status == FAT_CLUS_FREE &&
        strcmp(g_ents[2].name, "?VERWRT.BIN") == 0 && g_ents[2].is_deleted == 1 &&
        g_ents[2].clus_status == FAT_CLUS_ALLOC &&
        strcmp(g_ents[3].name, "NEWFILE.BIN") == 0 && g_ents[3].is_deleted == 0) {
        printf("[PASS] T1c: FAT12 root dir OK (LFN/Vol skipped, 2 active, 2 deleted: 1 FREE, 1 OVERWRITTEN)\n");
        passed++;
    } else {
        printf("[FAIL] T1c: FAT12 root dir mismatch (rc=%d cnt=%u act=%u del=%u free=%u)\n",
               rc, cnt, sum.active_entries, sum.deleted_candidates, sum.deleted_free_start);
        failed++;
    }
    ev_close(&ctx);

    /* -------------------------------------------------------------------
     * T2: TESTDATA\FAT16.IMG (cluster_count=4100 >= 4085, misleading label)
     * ------------------------------------------------------------------- */
    rc = ev_open(&ctx, "TESTDATA\\FAT16.IMG");
    if (rc != FX_OK) {
        printf("[FAIL] Setup: could not open TESTDATA\\FAT16.IMG (rc=%d)\n", rc);
        return 1;
    }

    rc = fat_parse_bpb(&ctx, &bpb);
    if (rc == FX_OK &&
        bpb.fat_type == FAT_TYPE_16 &&
        bpb.cluster_count == 4100UL &&
        bpb.first_data_sector == 39UL) {
        printf("[PASS] T2a: FAT16.IMG classified as FAT16 by cluster count (4100 >= 4085, ignoring label)\n");
        fat_print_bpb(&bpb);
        passed++;
    } else {
        printf("[FAIL] T2a: FAT16.IMG BPB mismatch (rc=%d type=%d clus=%lu)\n",
               rc, bpb.fat_type, bpb.cluster_count);
        failed++;
    }

    v2 = v3 = v4 = 0U;
    if (fat_read_entry(&ctx, &bpb, 2U, &v2) == FX_OK &&
        fat_read_entry(&ctx, &bpb, 3U, &v3) == FX_OK &&
        fat_read_entry(&ctx, &bpb, 4U, &v4) == FX_OK &&
        v2 == 0x0003U && v3 == 0xFFFFU && v4 == 0x0000U) {
        printf("[PASS] T2b: FAT16 entries exact (2->%04X, 3->%04X, 4->%04X)\n",
               v2, v3, v4);
        passed++;
    } else {
        printf("[FAIL] T2b: FAT16 entries mismatch (2->%04X, 3->%04X, 4->%04X)\n",
               v2, v3, v4);
        failed++;
    }

    rc = fat_scan_root_dir(&ctx, &bpb, g_ents, 16U, &cnt, &sum);
    fat_print_entries(g_ents, cnt);
    if (rc == FX_OK && cnt == 2U &&
        sum.active_entries == 1U &&
        sum.deleted_candidates == 1U &&
        sum.deleted_free_start == 1U &&
        strcmp(g_ents[0].name, "REPORT.TXT") == 0 && g_ents[0].is_deleted == 0 &&
        strcmp(g_ents[1].name, "?HOST.PDF") == 0 && g_ents[1].is_deleted == 1 &&
        g_ents[1].clus_status == FAT_CLUS_FREE) {
        printf("[PASS] T2c: FAT16 root dir OK (1 active, 1 deleted FREE candidate)\n");
        passed++;
    } else {
        printf("[FAIL] T2c: FAT16 root dir mismatch (rc=%d cnt=%u)\n", rc, cnt);
        failed++;
    }
    ev_close(&ctx);

    /* -------------------------------------------------------------------
     * T3: Non-FAT image (BADFS.IMG) & empty file rejected cleanly
     * ------------------------------------------------------------------- */
    rc = ev_open(&ctx, "TESTDATA\\BADFS.IMG");
    if (rc == FX_OK && fat_parse_bpb(&ctx, &bpb) == FX_ERR_FORMAT) {
        printf("[PASS] T3a: Non-FAT TESTDATA\\BADFS.IMG rejected cleanly (FX_ERR_FORMAT)\n");
        passed++;
    } else {
        printf("[FAIL] T3a: BADFS.IMG rejection failed\n");
        failed++;
    }
    ev_close(&ctx);

    rc = ev_open(&ctx, "TESTDATA\\EMPTY.BIN");
    if (rc == FX_OK && fat_parse_bpb(&ctx, &bpb) == FX_ERR_FORMAT) {
        printf("[PASS] T3b: Empty 0-byte TESTDATA\\EMPTY.BIN rejected cleanly (FX_ERR_FORMAT)\n");
        passed++;
    } else {
        printf("[FAIL] T3b: EMPTY.BIN rejection failed\n");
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
