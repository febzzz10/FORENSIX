/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\FAT16.C
 * Owner: Member 6 (FAT12/16 Analyzer, QA & Docs)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Read-only FAT12/FAT16 Boot Sector (BPB) parser, FAT table entry
 *          reader, and root directory / deleted-entry (0xE5) analyzer.
 *          Reads evidence strictly via EVIDENCE.H in small buffers (512 B).
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "FAT.H"

/* Small buffers in DGROUP (never loads full FAT/root dir or spikes stack) */
static BYTE g_fat_sec[512];
static FatDirEntry g_fat_entries[32];

static WORD fat_u16_le(const BYTE *p)
{
    return (WORD)((WORD)p[0] | ((WORD)p[1] << 8));
}

static DWORD fat_u32_le(const BYTE *p)
{
    return ((DWORD)p[0]) |
           ((DWORD)p[1] << 8) |
           ((DWORD)p[2] << 16) |
           ((DWORD)p[3] << 24);
}

static void format_83_name(const BYTE *raw, char *out, int is_deleted)
{
    int i;
    int len;
    int pos;
    int ext_len;
    BYTE ch;

    pos = 0;
    len = 8;
    while (len > 0 && raw[len - 1] == ' ') {
        len--;
    }

    for (i = 0; i < len; i++) {
        if (i == 0 && is_deleted) {
            out[pos++] = '?';
        } else {
            ch = raw[i];
            out[pos++] = (ch >= 0x20U && ch <= 0x7EU) ? (char)ch : '_';
        }
    }

    ext_len = 3;
    while (ext_len > 0 && raw[8 + ext_len - 1] == ' ') {
        ext_len--;
    }

    if (ext_len > 0) {
        out[pos++] = '.';
        for (i = 0; i < ext_len; i++) {
            ch = raw[8 + i];
            out[pos++] = (ch >= 0x20U && ch <= 0x7EU) ? (char)ch : '_';
        }
    }

    out[pos] = '\0';
}

int fat_parse_bpb(EvidenceCtx *ctx, FatBpb *bpb)
{
    WORD  bps;
    BYTE  spc;
    WORD  rsvd;
    BYTE  nfats;
    WORD  root_ent;
    WORD  tot16;
    DWORD tot32;
    DWORD tot_sec;
    WORD  fat_sz16;
    DWORD root_dir_sec;
    DWORD first_root;
    DWORD first_data;
    DWORD data_sec;
    DWORD clusters;
    int   i;

    if (ctx == NULL || !ev_is_open(ctx)) {
        return FX_ERR_NOT_LOAD;
    }

    if (bpb == NULL) {
        return FX_ERR_ARG;
    }

    memset(bpb, 0, sizeof(FatBpb));
    bpb->fat_type = FAT_TYPE_INVALID;

    if (ev_get_size(ctx) < 512UL) {
        return FX_ERR_FORMAT;
    }

    if (ev_read_chunk(ctx, 0UL, g_fat_sec, 512U) != 512U) {
        return FX_ERR_IO;
    }

    /* Validate 0x55 0xAA boot sector signature */
    if (g_fat_sec[510] != 0x55U || g_fat_sec[511] != 0xAAU) {
        return FX_ERR_FORMAT;
    }

    bps      = fat_u16_le(g_fat_sec + 11);
    spc      = g_fat_sec[13];
    rsvd     = fat_u16_le(g_fat_sec + 14);
    nfats    = g_fat_sec[16];
    root_ent = fat_u16_le(g_fat_sec + 17);
    tot16    = fat_u16_le(g_fat_sec + 19);
    fat_sz16 = fat_u16_le(g_fat_sec + 22);
    tot32    = fat_u32_le(g_fat_sec + 32);

    /* Validate BPB geometry fields */
    if (bps != 512U && bps != 1024U && bps != 2048U && bps != 4096U) {
        return FX_ERR_FORMAT;
    }
    if (spc == 0U || (spc & (BYTE)(spc - 1U)) != 0U) {
        return FX_ERR_FORMAT;
    }
    if (rsvd < 1U || nfats < 1U || root_ent == 0U || fat_sz16 == 0U) {
        return FX_ERR_FORMAT;
    }

    tot_sec = (tot16 != 0U) ? (DWORD)tot16 : tot32;
    if (tot_sec == 0UL) {
        return FX_ERR_FORMAT;
    }

    /* Microsoft FAT geometry calculations in 32-bit DWORD */
    root_dir_sec = (((DWORD)root_ent * 32UL) + ((DWORD)bps - 1UL)) / (DWORD)bps;
    first_root   = (DWORD)rsvd + ((DWORD)nfats * (DWORD)fat_sz16);
    first_data   = first_root + root_dir_sec;

    /* Guard against 32-bit underflow */
    if (tot_sec <= first_data) {
        return FX_ERR_FORMAT;
    }

    data_sec = tot_sec - first_data;
    clusters = data_sec / (DWORD)spc;

    bpb->bytes_per_sector    = bps;
    bpb->sectors_per_cluster = spc;
    bpb->reserved_sectors    = rsvd;
    bpb->num_fats            = nfats;
    bpb->root_entries        = root_ent;
    bpb->total_sectors       = tot_sec;
    bpb->sectors_per_fat     = fat_sz16;
    bpb->root_dir_sectors    = root_dir_sec;
    bpb->first_fat_sector    = (DWORD)rsvd;
    bpb->first_root_sector   = first_root;
    bpb->first_data_sector   = first_data;
    bpb->data_sectors        = data_sec;
    bpb->cluster_count       = clusters;

    for (i = 0; i < 8; i++) {
        BYTE ch = g_fat_sec[3 + i];
        bpb->oem_name[i] = (ch >= 0x20U && ch <= 0x7EU) ? (char)ch : ' ';
    }
    bpb->oem_name[8] = '\0';

    /* Strictly classify FAT type by Microsoft cluster-count rule */
    if (clusters < 4085UL) {
        bpb->fat_type = FAT_TYPE_12;
        return FX_OK;
    }
    if (clusters <= 65524UL) {
        bpb->fat_type = FAT_TYPE_16;
        return FX_OK;
    }

    bpb->fat_type = FAT_TYPE_32_UNSUP;
    return FX_ERR_FORMAT;
}

int fat_read_entry(
    EvidenceCtx  *ctx,
    const FatBpb *bpb,
    WORD          cluster,
    WORD         *entry_val)
{
    DWORD fat_start_byte;
    DWORD fat_byte_off;
    BYTE  raw2[2];
    WORD  raw16;

    if (ctx == NULL || !ev_is_open(ctx)) {
        return FX_ERR_NOT_LOAD;
    }

    if (bpb == NULL || entry_val == NULL) {
        return FX_ERR_ARG;
    }

    if (bpb->fat_type != FAT_TYPE_12 && bpb->fat_type != FAT_TYPE_16) {
        return FX_ERR_FORMAT;
    }

    if (cluster < 2U || (DWORD)cluster >= (bpb->cluster_count + 2UL)) {
        return FX_ERR_ARG;
    }

    fat_start_byte = bpb->first_fat_sector * (DWORD)bpb->bytes_per_sector;

    if (bpb->fat_type == FAT_TYPE_12) {
        fat_byte_off = (DWORD)cluster + ((DWORD)cluster >> 1);
    } else {
        fat_byte_off = (DWORD)cluster * 2UL;
    }

    if (ev_read_chunk(ctx, fat_start_byte + fat_byte_off, raw2, 2U) != 2U) {
        return FX_ERR_IO;
    }

    raw16 = fat_u16_le(raw2);

    if (bpb->fat_type == FAT_TYPE_12) {
        if ((cluster & 1U) != 0U) {
            *entry_val = (WORD)(raw16 >> 4);
        } else {
            *entry_val = (WORD)(raw16 & 0x0FFFU);
        }
    } else {
        *entry_val = raw16;
    }

    return FX_OK;
}

int fat_scan_root_dir(
    EvidenceCtx  *ctx,
    const FatBpb *bpb,
    FatDirEntry  *entries,
    WORD          max_entries,
    WORD         *out_count,
    FatSummary   *summary)
{
    DWORD root_start_byte;
    DWORD cur_off;
    WORD  idx;
    WORD  count;
    WORD  got;
    WORD  in_buf;
    WORD  pos;
    BYTE *raw;
    BYTE  attr;
    int   is_del;
    WORD  start_clus;
    DWORD fsize;
    WORD  fat_val;
    BYTE  cstatus;
    int   stop_scan;

    if (out_count != NULL) {
        *out_count = 0U;
    }

    if (ctx == NULL || !ev_is_open(ctx)) {
        return FX_ERR_NOT_LOAD;
    }

    if (bpb == NULL ||
        (bpb->fat_type != FAT_TYPE_12 && bpb->fat_type != FAT_TYPE_16)) {
        return FX_ERR_FORMAT;
    }

    if (summary != NULL) {
        memset(summary, 0, sizeof(FatSummary));
        summary->valid_fat           = 1;
        summary->fat_bits            = bpb->fat_type;
        summary->bytes_per_sector    = bpb->bytes_per_sector;
        summary->sectors_per_cluster = bpb->sectors_per_cluster;
        summary->reserved_sectors    = bpb->reserved_sectors;
        summary->num_fats            = bpb->num_fats;
        summary->root_entries        = bpb->root_entries;
        summary->total_sectors       = bpb->total_sectors;
        summary->sectors_per_fat     = bpb->sectors_per_fat;
        summary->cluster_count       = bpb->cluster_count;
    }

    root_start_byte = bpb->first_root_sector * (DWORD)bpb->bytes_per_sector;
    count = 0U;
    idx = 0U;
    stop_scan = 0;

    /* Read root directory on demand in 512-byte chunks (16 entries per read) */
    while (idx < bpb->root_entries && !stop_scan) {
        cur_off = root_start_byte + ((DWORD)idx * 32UL);
        got = ev_read_chunk(ctx, cur_off, g_fat_sec, 512U);
        if (got < 32U) {
            break;
        }

        in_buf = (WORD)(got / 32U);
        for (pos = 0U; pos < in_buf && idx < bpb->root_entries; pos++, idx++) {
            raw = g_fat_sec + (pos * 32U);

            /* 0x00 marks end of directory */
            if (raw[0] == 0x00U) {
                stop_scan = 1;
                break;
            }

            attr = raw[11];

            /* Skip Long File Name (LFN) entries and volume labels */
            if (attr == 0x0FU || (attr & 0x08U) != 0U) {
                continue;
            }

            is_del     = (raw[0] == 0xE5U) ? 1 : 0;
            start_clus = fat_u16_le(raw + 26);
            fsize      = fat_u32_le(raw + 28);
            fat_val    = 0U;

            if (start_clus < 2U ||
                (DWORD)start_clus >= (bpb->cluster_count + 2UL)) {
                cstatus = FAT_CLUS_INVALID;
            } else if (fat_read_entry(ctx, bpb, start_clus, &fat_val) != FX_OK) {
                cstatus = FAT_CLUS_INVALID;
            } else if (fat_val == 0U) {
                cstatus = FAT_CLUS_FREE;
            } else {
                cstatus = FAT_CLUS_ALLOC;
            }

            if (summary != NULL) {
                if (is_del) {
                    summary->deleted_candidates++;
                    if (cstatus == FAT_CLUS_FREE) {
                        summary->deleted_free_start++;
                    }
                } else {
                    summary->active_entries++;
                }
            }

            if (entries != NULL && count < max_entries) {
                format_83_name(raw, entries[count].name, is_del);
                entries[count].attr          = attr;
                entries[count].is_deleted    = (BYTE)is_del;
                entries[count].start_cluster = start_clus;
                entries[count].file_size     = fsize;
                entries[count].fat_entry_val = fat_val;
                entries[count].clus_status   = cstatus;
                count++;
            }
        }
    }

    if (out_count != NULL) {
        *out_count = count;
    }

    return FX_OK;
}

const char *fat_cluster_status_str(BYTE clus_status)
{
    switch (clus_status) {
        case FAT_CLUS_FREE:
            return "FREE / POTENTIALLY RECOVERABLE (contiguous)";
        case FAT_CLUS_ALLOC:
            return "ALLOCATED / LIKELY OVERWRITTEN";
        default:
            return "INVALID CLUSTER";
    }
}

void fat_print_bpb(const FatBpb *bpb)
{
    if (bpb == NULL) {
        return;
    }

    printf("-----------------------------------------------------------------------------\n");
    printf(" FAT%d BOOT SECTOR & BPB GEOMETRY (Classified by Cluster Count)\n",
           bpb->fat_type);
    printf("-----------------------------------------------------------------------------\n");
    printf(" OEM Name            : \"%s\"\n", bpb->oem_name);
    printf(" Bytes / Sector      : %u\n", (unsigned int)bpb->bytes_per_sector);
    printf(" Sectors / Cluster   : %u\n", (unsigned int)bpb->sectors_per_cluster);
    printf(" Reserved Sectors    : %u\n", (unsigned int)bpb->reserved_sectors);
    printf(" Number of FATs      : %u\n", (unsigned int)bpb->num_fats);
    printf(" Root Entry Count    : %u (Root Sectors: %lu)\n",
           (unsigned int)bpb->root_entries, bpb->root_dir_sectors);
    printf(" Sectors / FAT       : %u\n", (unsigned int)bpb->sectors_per_fat);
    printf(" Total Sectors       : %lu (First Data Sector: %lu)\n",
           bpb->total_sectors, bpb->first_data_sector);
    printf(" Data Clusters       : %lu -> FAT%d\n",
           bpb->cluster_count, bpb->fat_type);
    printf("-----------------------------------------------------------------------------\n");
}

void fat_print_entries(const FatDirEntry *entries, WORD count)
{
    WORD i;

    printf(" ROOT DIRECTORY ENTRIES (Active & Deleted 0xE5 Candidates)\n");
    printf("-----------------------------------------------------------------------------\n");

    if (entries == NULL || count == 0U) {
        printf(" No active or deleted file entries found in root directory.\n");
        printf("-----------------------------------------------------------------------------\n");
        return;
    }

    printf(" Name         State   Clus  Size     Cluster Status\n");
    printf(" ------------ ------- ----- -------- ----------------------------------------\n");
    for (i = 0U; i < count; i++) {
        printf(" %-12s %-7s %-5u %-8lu %s\n",
               entries[i].name,
               entries[i].is_deleted ? "DEL(E5)" : "ACTIVE",
               (unsigned int)entries[i].start_cluster,
               entries[i].file_size,
               entries[i].is_deleted ?
                   fat_cluster_status_str(entries[i].clus_status) :
                   ((entries[i].clus_status == FAT_CLUS_ALLOC) ?
                       "ALLOCATED (active chain)" : "UNALLOCATED / ZERO"));
    }
    printf("-----------------------------------------------------------------------------\n");
    printf(" Forensic Notice: A 0xE5 deleted entry is a candidate only; recoverability\n");
    printf(" is NOT guaranteed due to overwritten clusters or fragmentation.\n");
    printf("-----------------------------------------------------------------------------\n");
}

int fat_analyze_evidence(
    EvidenceCtx *ctx,
    FatSummary  *summary,
    int          print_details)
{
    FatBpb bpb;
    WORD   ent_count;
    int    rc;

    if (summary != NULL) {
        memset(summary, 0, sizeof(FatSummary));
    }

    rc = fat_parse_bpb(ctx, &bpb);
    if (rc != FX_OK) {
        if (print_details) {
            printf("[FAT16] Evidence is not a valid FAT12/FAT16 volume (rc=%d).\n", rc);
        }
        return rc;
    }

    ent_count = 0U;
    rc = fat_scan_root_dir(ctx, &bpb, g_fat_entries, 32U, &ent_count, summary);
    if (rc != FX_OK) {
        return rc;
    }

    if (print_details) {
        fat_print_bpb(&bpb);
        fat_print_entries(g_fat_entries, ent_count);
    }

    return FX_OK;
}
