/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\FAT.H
 * Owner: Member 6 (FAT12/16 Analyzer, QA & Docs)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Read-only FAT12/FAT16 Boot Sector (BPB) parser, cluster-count
 *          filesystem classifier, FAT entry reader, and root directory
 *          deleted-entry (0xE5) candidate inspector.
 * ========================================================================= */

#ifndef FAT_H
#define FAT_H

#include "FORENSIC.H"
#include "EVIDENCE.H"

/* FAT classification constants (strictly by Microsoft cluster-count rule) */
#define FAT_TYPE_INVALID   0
#define FAT_TYPE_12        12
#define FAT_TYPE_16        16
#define FAT_TYPE_32_UNSUP  32

/* Starting-cluster FAT table status for directory entries */
#define FAT_CLUS_FREE      0  /* FREE / POTENTIALLY RECOVERABLE (contiguous) */
#define FAT_CLUS_ALLOC     1  /* ALLOCATED / LIKELY OVERWRITTEN */
#define FAT_CLUS_INVALID   2  /* INVALID CLUSTER (< 2 or out of range) */

/* Decoded FAT12/FAT16 BIOS Parameter Block & geometry */
typedef struct {
    int    fat_type;
    WORD   bytes_per_sector;
    BYTE   sectors_per_cluster;
    WORD   reserved_sectors;
    BYTE   num_fats;
    WORD   root_entries;
    DWORD  total_sectors;
    WORD   sectors_per_fat;
    DWORD  root_dir_sectors;
    DWORD  first_fat_sector;
    DWORD  first_root_sector;
    DWORD  first_data_sector;
    DWORD  data_sectors;
    DWORD  cluster_count;
    char   oem_name[9];
} FatBpb;

/* Decoded root directory entry (active or deleted 0xE5 candidate) */
typedef struct {
    char   name[13];
    BYTE   attr;
    BYTE   is_deleted;
    WORD   start_cluster;
    DWORD  file_size;
    WORD   fat_entry_val;
    BYTE   clus_status;
} FatDirEntry;

/* Parse and validate 512-byte Boot Sector & BPB at offset 0.
 * Classifies FAT12 (<4085 clusters) vs FAT16 (4085..65524) strictly by
 * cluster count (never by BS_FilSysType label).
 * Returns FX_OK on valid FAT12/FAT16, or FX_ERR_FORMAT / FX_ERR_* on error. */
int fat_parse_bpb(EvidenceCtx *ctx, FatBpb *bpb);

/* Read 12-bit (FAT12 even/odd unpacked) or 16-bit (FAT16) FAT table entry
 * for 'cluster' directly from FAT #0 via EVIDENCE.H.
 * Returns FX_OK on success, or negative FX_ERR_* on error. */
int fat_read_entry(
    EvidenceCtx  *ctx,
    const FatBpb *bpb,
    WORD          cluster,
    WORD         *entry_val
);

/* Scan root directory sequentially in small on-demand reads.
 * Stops at 0x00, skips LFN (0x0F) and volume labels (attr & 0x08),
 * records active and deleted (0xE5) entries with starting-cluster status.
 * Returns FX_OK on success, or negative FX_ERR_* on error. */
int fat_scan_root_dir(
    EvidenceCtx  *ctx,
    const FatBpb *bpb,
    FatDirEntry  *entries,
    WORD          max_entries,
    WORD         *out_count,
    FatSummary   *summary
);

/* High-level FAT12/FAT16 analysis entry point (populates FatSummary and
 * optionally prints BPB geometry, root entries, and honest limitations). */
int fat_analyze_evidence(
    EvidenceCtx *ctx,
    FatSummary  *summary,
    int          print_details
);

/* Human-readable starting-cluster status string. */
const char *fat_cluster_status_str(BYTE clus_status);

/* Print BPB geometry and root directory entries table. */
void fat_print_bpb(const FatBpb *bpb);
void fat_print_entries(const FatDirEntry *entries, WORD count);

#endif /* FAT_H */
