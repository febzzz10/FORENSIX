/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: INCLUDE\FORENSIC.H
 * Owner: Member 1 (Project Lead & Integration)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * ========================================================================= */

#ifndef FORENSIC_H
#define FORENSIC_H

#include <stdio.h>

/* Fixed-width types for 16-bit Turbo C 3.0 (int = 16-bit, long = 32-bit) */
typedef unsigned char  BYTE;
typedef unsigned int   WORD;
typedef unsigned long  DWORD;

/* Version & identification */
#define FORENSIX_VERSION "1.0"

/* Chunked I/O & buffer discipline (fits safely inside 64 KB DGROUP) */
#define CHUNK_SIZE       4096U
#define OVERLAP_SIZE     16U
#define ASM_MAX_BUF_LEN  32767U

/* Bounded limits for 16-bit real-mode DOS */
#define MAX_PATH_LEN     64
#define MAX_SCAN_RESULTS 128
#define MAX_CARVE_RECS   64
#define MAX_FAT_ENTRIES  128

/* Standard return / error codes */
#define FX_OK            0
#define FX_ERR_ARG      -1
#define FX_ERR_OPEN     -2
#define FX_ERR_IO       -3
#define FX_ERR_EOF      -4
#define FX_ERR_FORMAT   -5
#define FX_ERR_LIMIT    -6
#define FX_ERR_NOT_LOAD -7

/* Supported binary signature format IDs */
#define FMT_UNKNOWN      0
#define FMT_BMP          1
#define FMT_JPG          2
#define FMT_PDF          3
#define FMT_PNG          4
#define FMT_ZIP          5

/* Forensic classification stages (honest reporting contract) */
#define STAGE_SIG_DETECTED   1
#define STAGE_CANDIDATE      2
#define STAGE_VALIDATED      3
#define STAGE_RECOVERED      4
#define STAGE_REJECTED       5

/* Evidence context (read-only gateway state) */
typedef struct {
    FILE  *fp;
    char   path[MAX_PATH_LEN];
    DWORD  file_size;
    DWORD  current_offset;
    int    is_open;
} EvidenceCtx;

/* Single detected signature hit */
typedef struct {
    DWORD  offset;
    BYTE   fmt_id;
    BYTE   stage;
} ScanResult;

/* Single carving record */
typedef struct {
    DWORD  start_offset;
    DWORD  carved_size;
    BYTE   fmt_id;
    BYTE   stage;
    char   out_path[MAX_PATH_LEN];
} CarveRecord;

/* Summary of a carving pass */
typedef struct {
    WORD   total_candidates;
    WORD   validated_count;
    WORD   recovered_count;
    WORD   rejected_count;
    CarveRecord records[MAX_CARVE_RECS];
} CarveSummary;

/* Summary of FAT12/FAT16 analysis */
typedef struct {
    int    valid_fat;
    int    fat_bits;          /* 12 or 16 */
    WORD   bytes_per_sector;
    BYTE   sectors_per_cluster;
    WORD   reserved_sectors;
    BYTE   num_fats;
    WORD   root_entries;
    DWORD  total_sectors;
    WORD   sectors_per_fat;
    DWORD  cluster_count;
    WORD   active_entries;
    WORD   deleted_candidates;
    WORD   deleted_free_start;
} FatSummary;

/* Global application session state (shared by UI & Reporter) */
typedef struct {
    EvidenceCtx  ev;
    int          scan_done;
    int          scan_used_asm;
    WORD         scan_count;
    ScanResult   scan_results[MAX_SCAN_RESULTS];

    int          carve_done;
    CarveSummary carve_summary;

    int          crc_done;
    int          crc_used_asm;
    WORD         crc16_value;

    int          fat_done;
    FatSummary   fat_summary;
} AppState;

#endif /* FORENSIC_H */
