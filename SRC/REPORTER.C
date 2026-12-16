/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\REPORTER.C
 * Owner: Member 1 (Project Lead & Integration)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Plain-text forensic report generator exporting verified session
 *          findings to REPORTS\*.TXT without fabricating unexecuted data.
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <dos.h>
#include "REPORTER.H"

static int has_reports_prefix(const char *path)
{
    const char *prefix;
    int i;

    prefix = "REPORTS\\";
    for (i = 0; i < 8; i++) {
        if (path[i] == '\0') {
            return 0;
        }
        if (toupper((unsigned char)path[i]) != (int)prefix[i]) {
            return 0;
        }
    }
    return (path[8] != '\0') ? 1 : 0;
}

static void write_divider(FILE *fp)
{
    fprintf(fp, "=============================================================================\n");
}

static void write_subdivider(FILE *fp)
{
    fprintf(fp, "-----------------------------------------------------------------------------\n");
}

void rpt_init_bundle(ReportBundle *bundle, const EvidenceCtx *ev)
{
    if (bundle == NULL) {
        return;
    }
    memset(bundle, 0, sizeof(ReportBundle));
    bundle->ev = ev;
}

int rpt_generate_file(const ReportBundle *bundle, const char *out_path)
{
    FILE        *fp;
    struct date  d;
    struct time  t;
    DWORD        ev_size;
    DWORD        chunks;
    WORD         i;
    WORD         shown;
    WORD         rec_crc;

    if (bundle == NULL || out_path == NULL || out_path[0] == '\0') {
        return FX_ERR_ARG;
    }

    if (bundle->ev == NULL || !ev_is_open(bundle->ev)) {
        return FX_ERR_NOT_LOAD;
    }

    /* Enforce isolated output strictly under REPORTS\ */
    if (!has_reports_prefix(out_path)) {
        return FX_ERR_ARG;
    }

    fp = fopen(out_path, "w");
    if (fp == NULL) {
        return FX_ERR_OPEN;
    }

    getdate(&d);
    gettime(&t);

    ev_size = ev_get_size(bundle->ev);
    chunks  = (ev_size + (DWORD)CHUNK_SIZE - 1UL) / (DWORD)CHUNK_SIZE;

    /* -------------------------------------------------------------------
     * 1. Application Banner
     * ------------------------------------------------------------------- */
    write_divider(fp);
    fprintf(fp, " FORENSIX v%s - DIGITAL FORENSICS & FILE RECOVERY REPORT\n",
            FORENSIX_VERSION);
    fprintf(fp, " Architecture : Hybrid Turbo C 3.0 (C89) + 8086 MASM 6.11 (SMALL Model)\n");
    fprintf(fp, " Platform     : 16-bit Real-Mode MS-DOS (DOSBox Emulation)\n");
    write_divider(fp);
    fprintf(fp, "\n");

    /* -------------------------------------------------------------------
     * 2. Analysis Timestamp & Evidence Metadata
     * ------------------------------------------------------------------- */
    fprintf(fp, "[SECTION 1] ANALYSIS TIMESTAMP & EVIDENCE METADATA\n");
    write_subdivider(fp);
    fprintf(fp, " Report Timestamp : %04d-%02d-%02d %02d:%02d:%02d (DOS System Clock)\n",
            (int)d.da_year, (int)d.da_mon, (int)d.da_day,
            (int)t.ti_hour, (int)t.ti_min, (int)t.ti_sec);
    fprintf(fp, " Report Output    : %s\n", out_path);
    fprintf(fp, " Evidence Path    : %s\n", bundle->ev->path);
    fprintf(fp, " Access Mode      : Read-Only Binary (\"rb\") - Source Unmodified\n");
    fprintf(fp, " Evidence Size    : %lu bytes (0x%08lX)\n", ev_size, ev_size);
    fprintf(fp, " 4KB Chunk Count  : %lu (Chunk Size: %u bytes, Overlap: %u bytes)\n",
            chunks, (unsigned int)CHUNK_SIZE, (unsigned int)OVERLAP_SIZE);
    fprintf(fp, "\n");

    /* -------------------------------------------------------------------
     * 3. Signature Detection Results
     * ------------------------------------------------------------------- */
    fprintf(fp, "[SECTION 2] BINARY SIGNATURE DETECTION RESULTS\n");
    write_subdivider(fp);
    if (!bundle->has_scan) {
        fprintf(fp, " Status : Not executed in this session.\n");
    } else {
        fprintf(fp, " Engine : %s\n",
                bundle->scan_used_asm ? "8086 MASM (ASM\\SCANNER.ASM)" :
                                        "C Reference (SRC\\SIGSCAN.C)");
        fprintf(fp, " Total  : %u signature(s) detected\n",
                (unsigned int)bundle->scan_count);
        if (bundle->scan_count > 0U && bundle->scan_results != NULL) {
            fprintf(fp, " #    Format   Hex Offset   Dec Offset   Classification\n");
            fprintf(fp, " ---- -------- ------------ ------------ --------------------\n");
            for (i = 0U; i < bundle->scan_count; i++) {
                fprintf(fp, " %-4u %-8s 0x%08lX   %-12lu Signature Detected\n",
                        (unsigned int)(i + 1U),
                        sig_format_name(bundle->scan_results[i].fmt_id),
                        bundle->scan_results[i].offset,
                        bundle->scan_results[i].offset);
            }
        }
    }
    fprintf(fp, "\n");

    /* -------------------------------------------------------------------
     * 4. File Carving & Recovery Summary
     * ------------------------------------------------------------------- */
    fprintf(fp, "[SECTION 3] FILE CARVING & RECOVERY SUMMARY (CONTIGUOUS ONLY)\n");
    write_subdivider(fp);
    if (!bundle->has_carve || bundle->carve_summary == NULL) {
        fprintf(fp, " Status : Not executed in this session.\n");
    } else {
        fprintf(fp, " Candidates : %u | Validated : %u | Recovered : %u | Rejected : %u\n",
                (unsigned int)bundle->carve_summary->total_candidates,
                (unsigned int)bundle->carve_summary->validated_count,
                (unsigned int)bundle->carve_summary->recovered_count,
                (unsigned int)bundle->carve_summary->rejected_count);
        shown = bundle->carve_summary->total_candidates;
        if (shown > MAX_CARVE_RECS) {
            shown = MAX_CARVE_RECS;
        }
        if (shown > 0U) {
            fprintf(fp, " #   Fmt  Offset     Size     Stage      Output / Reason\n");
            fprintf(fp, " --- ---- ---------- -------- ---------- --------------------------------\n");
            for (i = 0U; i < shown; i++) {
                fprintf(fp, " %-3u %-4s 0x%08lX %-8lu %-10s %s\n",
                        (unsigned int)(i + 1U),
                        sig_format_name(bundle->carve_summary->records[i].fmt_id),
                        bundle->carve_summary->records[i].start_offset,
                        bundle->carve_summary->records[i].carved_size,
                        (bundle->carve_summary->records[i].stage == STAGE_RECOVERED) ?
                            "RECOVERED" : "REJECTED",
                        bundle->carve_summary->records[i].out_path);
            }
        }
    }
    fprintf(fp, "\n");

    /* -------------------------------------------------------------------
     * 5. Integrity Verification Results (CRC-16/ARC)
     * ------------------------------------------------------------------- */
    fprintf(fp, "[SECTION 4] INTEGRITY VERIFICATION (CRC-16/ARC, POLY 0xA001)\n");
    write_subdivider(fp);
    if (!bundle->has_crc) {
        fprintf(fp, " Status : Not executed in this session.\n");
    } else {
        fprintf(fp, " Engine          : %s\n",
                bundle->crc_used_asm ? "8086 MASM (ASM\\CRC16.ASM)" :
                                       "C Reference (SRC\\CRCMGR.C)");
        fprintf(fp, " Source Evidence : 0x%04X (%s)\n",
                (unsigned int)bundle->ev_crc16, bundle->ev->path);
        if (bundle->has_crc_cmp && bundle->cmp_label != NULL) {
            fprintf(fp, " Compared Target : 0x%04X (%s) -> %s\n",
                    (unsigned int)bundle->cmp_crc16,
                    bundle->cmp_label,
                    crc16_compare(bundle->ev_crc16, bundle->cmp_crc16) ?
                        "MATCH" : "MISMATCH");
        }
        if (bundle->has_carve && bundle->carve_summary != NULL &&
            bundle->carve_summary->recovered_count > 0U) {
            shown = bundle->carve_summary->total_candidates;
            if (shown > MAX_CARVE_RECS) {
                shown = MAX_CARVE_RECS;
            }
            fprintf(fp, " Recovered File Checksums (CRC-16/ARC via 8086 MASM):\n");
            for (i = 0U; i < shown; i++) {
                if (bundle->carve_summary->records[i].stage == STAGE_RECOVERED) {
                    rec_crc = 0U;
                    if (crc16_file(bundle->carve_summary->records[i].out_path,
                                   &rec_crc, 1) == FX_OK) {
                        fprintf(fp, "   %-28s -> 0x%04X\n",
                                bundle->carve_summary->records[i].out_path,
                                (unsigned int)rec_crc);
                    } else {
                        fprintf(fp, "   %-28s -> (read error)\n",
                                bundle->carve_summary->records[i].out_path);
                    }
                }
            }
        }
        fprintf(fp, " Disclaimer      : CRC-16/ARC detects accidental corruption/change ONLY.\n");
        fprintf(fp, "                   It is NOT a cryptographic hash or tamper-proof seal.\n");
    }
    fprintf(fp, "\n");

    /* -------------------------------------------------------------------
     * 6. FAT12/FAT16 Filesystem Analysis
     * ------------------------------------------------------------------- */
    fprintf(fp, "[SECTION 5] FAT12/FAT16 FILESYSTEM ANALYSIS\n");
    write_subdivider(fp);
    if (!bundle->has_fat) {
        fprintf(fp, " Status : Not executed in this session.\n");
    } else if (!bundle->fat_valid || bundle->fat_summary == NULL) {
        fprintf(fp, " Status : Not a valid FAT12/FAT16 image (BPB validation failed).\n");
    } else {
        fprintf(fp, " Filesystem Type     : FAT%d (classified strictly by cluster count)\n",
                bundle->fat_summary->fat_bits);
        if (bundle->fat_bpb != NULL) {
            fprintf(fp, " OEM Name            : \"%s\"\n", bundle->fat_bpb->oem_name);
            fprintf(fp, " First Data Sector   : %lu\n", bundle->fat_bpb->first_data_sector);
        }
        fprintf(fp, " Bytes / Sector      : %u | Sectors / Cluster : %u\n",
                (unsigned int)bundle->fat_summary->bytes_per_sector,
                (unsigned int)bundle->fat_summary->sectors_per_cluster);
        fprintf(fp, " Reserved Sectors    : %u | Number of FATs    : %u | Sectors/FAT : %u\n",
                (unsigned int)bundle->fat_summary->reserved_sectors,
                (unsigned int)bundle->fat_summary->num_fats,
                (unsigned int)bundle->fat_summary->sectors_per_fat);
        fprintf(fp, " Root Entries        : %u | Total Sectors     : %lu | Clusters : %lu\n",
                (unsigned int)bundle->fat_summary->root_entries,
                bundle->fat_summary->total_sectors,
                bundle->fat_summary->cluster_count);
        fprintf(fp, " Active Entries      : %u | Deleted (0xE5)    : %u (Free Start: %u)\n",
                (unsigned int)bundle->fat_summary->active_entries,
                (unsigned int)bundle->fat_summary->deleted_candidates,
                (unsigned int)bundle->fat_summary->deleted_free_start);
        if (bundle->fat_entries != NULL && bundle->fat_entry_count > 0U) {
            fprintf(fp, " Name         State   Clus  Size     Cluster Status\n");
            fprintf(fp, " ------------ ------- ----- -------- ------------------------------------\n");
            for (i = 0U; i < bundle->fat_entry_count; i++) {
                fprintf(fp, " %-12s %-7s %-5u %-8lu %s\n",
                        bundle->fat_entries[i].name,
                        bundle->fat_entries[i].is_deleted ? "DEL(E5)" : "ACTIVE",
                        (unsigned int)bundle->fat_entries[i].start_cluster,
                        bundle->fat_entries[i].file_size,
                        bundle->fat_entries[i].is_deleted ?
                            fat_cluster_status_str(bundle->fat_entries[i].clus_status) :
                            ((bundle->fat_entries[i].clus_status == FAT_CLUS_ALLOC) ?
                                "ALLOCATED (active chain)" : "UNALLOCATED / ZERO"));
            }
        }
    }
    fprintf(fp, "\n");

    /* -------------------------------------------------------------------
     * 7. Errors, Warnings & Honest Technical Limitations
     * ------------------------------------------------------------------- */
    fprintf(fp, "[SECTION 6] WARNINGS, ERRORS & TECHNICAL LIMITATIONS\n");
    write_subdivider(fp);
    if (bundle->warning_note != NULL && bundle->warning_note[0] != '\0') {
        fprintf(fp, " Session Notes : %s\n", bundle->warning_note);
    } else {
        fprintf(fp, " Session Notes : None.\n");
    }
    fprintf(fp, " Limitations   :\n");
    fprintf(fp, "   1. Read-only static image analysis only (no live physical acquisition).\n");
    fprintf(fp, "   2. Executed inside 16-bit real-mode MS-DOS emulation (DOSBox).\n");
    fprintf(fp, "   3. Contiguous BMP/JPEG/PDF carving only (no fragmented reconstruction).\n");
    fprintf(fp, "   4. CRC-16/ARC is non-cryptographic (accidental corruption check only).\n");
    fprintf(fp, "   5. FAT 0xE5 deleted entries are candidates; intact recovery not guaranteed.\n");
    write_divider(fp);

    if (ferror(fp)) {
        fclose(fp);
        return FX_ERR_IO;
    }

    if (fclose(fp) != 0) {
        return FX_ERR_IO;
    }

    return FX_OK;
}
