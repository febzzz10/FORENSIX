/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\MENU.C
 * Owner: Member 1 (Project Lead & Integration)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: 8-option 80x25 text-mode DOS UI wiring all forensic modules
 *          with safe line-buffered input and strict state isolation.
 * ========================================================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "MENU.H"

static int read_line(char *buf, int max_len)
{
    size_t len;

    if (fgets(buf, max_len, stdin) == NULL) {
        return 0;
    }

    len = strlen(buf);
    while (len > 0U && (buf[len - 1U] == '\n' || buf[len - 1U] == '\r')) {
        buf[len - 1U] = '\0';
        len--;
    }
    return 1;
}

static int read_int_choice(const char *prompt, int *out_val)
{
    char  line[80];
    char *endp;
    long  val;

    printf("%s", prompt);
    if (!read_line(line, (int)sizeof(line))) {
        return 0;
    }

    if (line[0] == '\0') {
        *out_val = -1;
        return 1;
    }

    val = strtol(line, &endp, 10);
    if (endp == line) {
        *out_val = -1;
        return 1;
    }

    *out_val = (int)val;
    return 1;
}

static int parse_hex_bytes(const char *str, BYTE *out, WORD max_len)
{
    WORD count;
    int  hi;
    int  lo;
    int  ch;

    count = 0U;
    while (*str != '\0') {
        while (*str == ' ' || *str == '\t') {
            str++;
        }
        if (*str == '\0') {
            break;
        }
        if (count >= max_len) {
            return -1;
        }

        ch = (unsigned char)*str;
        if (ch >= '0' && ch <= '9') hi = ch - '0';
        else if (ch >= 'A' && ch <= 'F') hi = (ch - 'A') + 10;
        else if (ch >= 'a' && ch <= 'f') hi = (ch - 'a') + 10;
        else return -1;
        str++;

        ch = (unsigned char)*str;
        if (ch >= '0' && ch <= '9') lo = ch - '0';
        else if (ch >= 'A' && ch <= 'F') lo = (ch - 'A') + 10;
        else if (ch >= 'a' && ch <= 'f') lo = (ch - 'a') + 10;
        else return -1;
        str++;

        out[count++] = (BYTE)((hi << 4) | lo);
    }

    return (int)count;
}

void menu_session_init(ForensixSession *session)
{
    if (session == NULL) {
        return;
    }
    memset(session, 0, sizeof(ForensixSession));
}

void menu_session_reset_results(ForensixSession *session)
{
    if (session == NULL) {
        return;
    }

    session->has_scan        = 0;
    session->scan_used_asm   = 0;
    session->scan_count      = 0U;

    session->has_carve       = 0;
    memset(&session->carve_summary, 0, sizeof(CarveSummary));

    session->has_crc         = 0;
    session->crc_used_asm    = 0;
    session->ev_crc16        = 0U;
    session->has_crc_cmp     = 0;
    session->cmp_label[0]    = '\0';
    session->cmp_crc16       = 0U;

    session->has_fat         = 0;
    session->fat_valid       = 0;
    memset(&session->fat_bpb, 0, sizeof(FatBpb));
    memset(&session->fat_summary, 0, sizeof(FatSummary));
    session->fat_entry_count = 0U;

    session->warning_note[0] = '\0';
}

static int require_evidence(const ForensixSession *s)
{
    if (!ev_is_open(&s->ev)) {
        printf("\n[ERROR] No evidence file loaded. Use Option 1 to open an image first.\n");
        return 0;
    }
    return 1;
}

/* Option 1: Evidence Management */
static void handle_evidence(ForensixSession *s)
{
    char path[MAX_PATH_LEN];
    int  sub;
    int  rc;

    printf("\n--- [1] EVIDENCE MANAGEMENT ---\n");
    printf(" 1. Open Evidence Image (Read-Only)\n");
    printf(" 2. Display Current Evidence Metadata\n");
    printf(" 3. Close Current Evidence\n");
    printf(" 0. Return to Main Menu\n");

    if (!read_int_choice("Select (0-3): ", &sub)) {
        return;
    }

    if (sub == 1) {
        printf("Enter evidence path (DOS 8.3, e.g. TESTDATA\\CRVTEST.BIN): ");
        if (!read_line(path, (int)sizeof(path))) {
            return;
        }
        /* Always clear stale analysis state when switching evidence */
        menu_session_reset_results(s);
        rc = ev_open(&s->ev, path);
        if (rc == FX_OK) {
            printf("[OK] Evidence opened strictly read-only. Prior session results reset.\n");
            ev_print_metadata(&s->ev);
        } else {
            printf("[ERROR] Failed to open \"%s\" (rc=%d).\n", path, rc);
        }
    } else if (sub == 2) {
        ev_print_metadata(&s->ev);
    } else if (sub == 3) {
        ev_close(&s->ev);
        menu_session_reset_results(s);
        printf("[OK] Evidence closed and session results cleared.\n");
    } else if (sub != 0) {
        printf("[ERROR] Invalid submenu selection.\n");
    }
}

/* Option 2: Hexadecimal Analyzer */
static void handle_hexview(ForensixSession *s)
{
    char  line[80];
    char *endp;
    DWORD offset;
    DWORD found_off;
    WORD  num_bytes;
    BYTE  pat[HEX_MAX_SEARCH_PAT];
    int   pat_len;
    int   sub;
    int   rc;

    if (!require_evidence(s)) {
        return;
    }

    printf("\n--- [2] HEXADECIMAL ANALYZER ---\n");
    printf(" 1. Dump Hex/ASCII Range\n");
    printf(" 2. Search Hex Byte Sequence\n");
    printf(" 3. Interactive Hex Pager\n");
    printf(" 0. Return to Main Menu\n");

    if (!read_int_choice("Select (0-3): ", &sub)) {
        return;
    }

    if (sub == 1) {
        printf("Start offset (dec or 0xHEX): ");
        if (!read_line(line, (int)sizeof(line))) return;
        offset = strtoul(line, &endp, 0);
        if (endp == line) {
            printf("[ERROR] Invalid offset.\n");
            return;
        }

        printf("Byte count (1..4096, default 64): ");
        if (!read_line(line, (int)sizeof(line))) return;
        if (line[0] == '\0') {
            num_bytes = 64U;
        } else {
            unsigned long cnt = strtoul(line, &endp, 10);
            if (endp == line || cnt == 0UL || cnt > 4096UL) {
                printf("[ERROR] Invalid byte count.\n");
                return;
            }
            num_bytes = (WORD)cnt;
        }

        rc = hex_dump_range(&s->ev, offset, num_bytes);
        if (rc != FX_OK) {
            printf("[HEXVIEW] Dump returned rc=%d (offset may be at/past EOF).\n", rc);
        }
    } else if (sub == 2) {
        printf("Enter hex bytes (e.g. FF D8 FF, max %u bytes): ",
               (unsigned int)HEX_MAX_SEARCH_PAT);
        if (!read_line(line, (int)sizeof(line))) return;
        pat_len = parse_hex_bytes(line, pat, HEX_MAX_SEARCH_PAT);
        if (pat_len <= 0) {
            printf("[ERROR] Invalid hex pattern.\n");
            return;
        }

        rc = hex_search_bytes(&s->ev, 0UL, pat, (WORD)pat_len, &found_off);
        if (rc == 1) {
            printf("[HEXVIEW] Match found at offset 0x%08lX (%lu).\n",
                   found_off, found_off);
        } else if (rc == 0) {
            printf("[HEXVIEW] Pattern not found.\n");
        } else {
            printf("[ERROR] Search failed (rc=%d).\n", rc);
        }
    } else if (sub == 3) {
        hex_interactive_viewer(&s->ev);
    } else if (sub != 0) {
        printf("[ERROR] Invalid submenu selection.\n");
    }
}

/* Option 3: Signature Scanner (8086 MASM SCANNER.ASM) */
static void handle_sigscan(ForensixSession *s)
{
    int rc;

    if (!require_evidence(s)) {
        return;
    }

    printf("\n--- [3] SIGNATURE SCANNER (8086 MASM SCANNER.ASM) ---\n");
    rc = scan_evidence_signatures(&s->ev,
                                  s->scan_results,
                                  MAX_SCAN_RESULTS,
                                  1,
                                  &s->scan_count);
    if (rc == FX_OK) {
        s->has_scan      = 1;
        s->scan_used_asm = 1;
        sig_print_results(s->scan_results, s->scan_count, 1);
    } else {
        printf("[ERROR] Signature scan failed (rc=%d).\n", rc);
    }
}

/* Option 4: File Carving & Recovery */
static void handle_carving(ForensixSession *s)
{
    int rc;

    if (!require_evidence(s)) {
        return;
    }

    printf("\n--- [4] FILE CARVING & RECOVERY (RECOVER\\) ---\n");
    if (!s->has_scan) {
        printf("[INFO] Running 8086 MASM signature scan before carving...\n");
        rc = scan_evidence_signatures(&s->ev,
                                      s->scan_results,
                                      MAX_SCAN_RESULTS,
                                      1,
                                      &s->scan_count);
        if (rc != FX_OK) {
            printf("[ERROR] Pre-carve scan failed (rc=%d).\n", rc);
            return;
        }
        s->has_scan      = 1;
        s->scan_used_asm = 1;
    }

    rc = carve_candidates(&s->ev,
                          s->scan_results,
                          s->scan_count,
                          &s->carve_summary);
    if (rc == FX_OK) {
        s->has_carve = 1;
        carve_print_summary(&s->carve_summary);
    } else {
        printf("[ERROR] Carving failed (rc=%d).\n", rc);
    }
}

/* Option 5: Integrity Verification (8086 MASM CRC16.ASM) */
static void handle_integrity(ForensixSession *s)
{
    char path[MAX_PATH_LEN];
    WORD other_crc;
    int  sub;
    int  rc;

    if (!require_evidence(s)) {
        return;
    }

    printf("\n--- [5] INTEGRITY VERIFICATION (8086 MASM CRC-16/ARC) ---\n");
    printf(" 1. Compute Source Evidence CRC-16/ARC\n");
    printf(" 2. Compute CRC-16/ARC of Any File Path\n");
    printf(" 3. Compare Source Evidence vs. Another File\n");
    printf(" 0. Return to Main Menu\n");

    if (!read_int_choice("Select (0-3): ", &sub)) {
        return;
    }

    if (sub == 1) {
        rc = crc16_evidence(&s->ev, &s->ev_crc16, 1);
        if (rc == FX_OK) {
            s->has_crc      = 1;
            s->crc_used_asm = 1;
            crc16_print_report(s->ev.path, s->ev_crc16, 1);
        } else {
            printf("[ERROR] CRC-16 calculation failed (rc=%d).\n", rc);
        }
    } else if (sub == 2) {
        printf("Enter file path (e.g. RECOVER\\REC_0001.BMP): ");
        if (!read_line(path, (int)sizeof(path))) return;
        rc = crc16_file(path, &other_crc, 1);
        if (rc == FX_OK) {
            crc16_print_report(path, other_crc, 1);
        } else {
            printf("[ERROR] Could not compute CRC-16 for \"%s\" (rc=%d).\n", path, rc);
        }
    } else if (sub == 3) {
        if (!s->has_crc) {
            rc = crc16_evidence(&s->ev, &s->ev_crc16, 1);
            if (rc != FX_OK) {
                printf("[ERROR] Source CRC-16 failed (rc=%d).\n", rc);
                return;
            }
            s->has_crc      = 1;
            s->crc_used_asm = 1;
        }
        printf("Enter file path to compare against source evidence: ");
        if (!read_line(path, (int)sizeof(path))) return;
        rc = crc16_file(path, &other_crc, 1);
        if (rc == FX_OK) {
            s->has_crc_cmp = 1;
            strcpy(s->cmp_label, path);
            s->cmp_crc16 = other_crc;
            crc16_print_compare(s->ev.path, s->ev_crc16, path, other_crc);
        } else {
            printf("[ERROR] Could not read comparison file \"%s\" (rc=%d).\n", path, rc);
        }
    } else if (sub != 0) {
        printf("[ERROR] Invalid submenu selection.\n");
    }
}

/* Option 6: FAT12/FAT16 Filesystem Analysis */
static void handle_fat(ForensixSession *s)
{
    int rc;

    if (!require_evidence(s)) {
        return;
    }

    printf("\n--- [6] FAT12/FAT16 FILESYSTEM ANALYSIS ---\n");
    s->has_fat         = 1;
    s->fat_valid       = 0;
    s->fat_entry_count = 0U;

    rc = fat_parse_bpb(&s->ev, &s->fat_bpb);
    if (rc != FX_OK) {
        printf("[FAT16] Evidence is not a valid FAT12/FAT16 volume (rc=%d).\n", rc);
        strcpy(s->warning_note, "Evidence is not a valid FAT12/FAT16 filesystem image.");
        return;
    }

    rc = fat_scan_root_dir(&s->ev,
                           &s->fat_bpb,
                           s->fat_entries,
                           SESSION_MAX_FAT_ENTS,
                           &s->fat_entry_count,
                           &s->fat_summary);
    if (rc == FX_OK) {
        s->fat_valid = 1;
        fat_print_bpb(&s->fat_bpb);
        fat_print_entries(s->fat_entries, s->fat_entry_count);
    } else {
        printf("[ERROR] FAT root directory scan failed (rc=%d).\n", rc);
    }
}

/* Option 7: Generate Forensic Report */
static void handle_report(ForensixSession *s)
{
    ReportBundle bnd;
    char         path[MAX_PATH_LEN];
    int          rc;

    if (!require_evidence(s)) {
        return;
    }

    printf("\n--- [7] GENERATE FORENSIC REPORT ---\n");
    printf("Report output path [Enter for %s]: ", RPT_DEFAULT_PATH);
    if (!read_line(path, (int)sizeof(path))) {
        return;
    }
    if (path[0] == '\0') {
        strcpy(path, RPT_DEFAULT_PATH);
    }

    rpt_init_bundle(&bnd, &s->ev);

    if (s->has_scan) {
        bnd.has_scan      = 1;
        bnd.scan_used_asm = s->scan_used_asm;
        bnd.scan_results  = s->scan_results;
        bnd.scan_count    = s->scan_count;
    }
    if (s->has_carve) {
        bnd.has_carve     = 1;
        bnd.carve_summary = &s->carve_summary;
    }
    if (s->has_crc) {
        bnd.has_crc       = 1;
        bnd.crc_used_asm  = s->crc_used_asm;
        bnd.ev_crc16      = s->ev_crc16;
        if (s->has_crc_cmp) {
            bnd.has_crc_cmp = 1;
            bnd.cmp_label   = s->cmp_label;
            bnd.cmp_crc16   = s->cmp_crc16;
        }
    }
    if (s->has_fat) {
        bnd.has_fat   = 1;
        bnd.fat_valid = s->fat_valid;
        if (s->fat_valid) {
            bnd.fat_bpb         = &s->fat_bpb;
            bnd.fat_summary     = &s->fat_summary;
            bnd.fat_entries     = s->fat_entries;
            bnd.fat_entry_count = s->fat_entry_count;
        }
    }
    if (s->warning_note[0] != '\0') {
        bnd.warning_note = s->warning_note;
    }

    rc = rpt_generate_file(&bnd, path);
    if (rc == FX_OK) {
        printf("[OK] Forensic report written to %s\n", path);
    } else {
        printf("[ERROR] Failed to write report \"%s\" (rc=%d).\n", path, rc);
        printf("        Ensure path starts with REPORTS\\ in DOS 8.3 format.\n");
    }
}

static void print_main_menu(const ForensixSession *s)
{
    printf("\n=============================================================================\n");
    printf(" FORENSIX v%s - Hybrid C & 8086 MASM Digital Forensics Engine (16-Bit DOS)\n",
           FORENSIX_VERSION);
    printf("=============================================================================\n");
    if (ev_is_open(&s->ev)) {
        printf(" Evidence : %s (%lu bytes) [READ-ONLY]\n",
               s->ev.path, ev_get_size(&s->ev));
    } else {
        printf(" Evidence : (None loaded)\n");
    }
    printf("-----------------------------------------------------------------------------\n");
    printf(" 1. Evidence Management      (Open / Metadata / Close)\n");
    printf(" 2. Hexadecimal Analyzer     (Dump / Search / Interactive Pager)\n");
    printf(" 3. Signature Scanner        (8086 MASM SCANNER.ASM)\n");
    printf(" 4. File Recovery            (Contiguous BMP / JPEG / PDF -> RECOVER\\)\n");
    printf(" 5. Integrity Verification   (8086 MASM CRC-16/ARC 0xA001)\n");
    printf(" 6. FAT Filesystem Analysis  (FAT12 / FAT16 BPB & Deleted 0xE5)\n");
    printf(" 7. Generate Forensic Report (Export to REPORTS\\*.TXT)\n");
    printf(" 8. Exit\n");
    printf("-----------------------------------------------------------------------------\n");
}

void menu_run_loop(ForensixSession *session)
{
    int choice;

    if (session == NULL) {
        return;
    }

    for (;;) {
        print_main_menu(session);
        if (!read_int_choice("Select option (1-8): ", &choice)) {
            printf("\n[FORENSIX] End of input reached. Closing session cleanly.\n");
            break;
        }

        switch (choice) {
            case 1: handle_evidence(session);  break;
            case 2: handle_hexview(session);   break;
            case 3: handle_sigscan(session);   break;
            case 4: handle_carving(session);   break;
            case 5: handle_integrity(session); break;
            case 6: handle_fat(session);       break;
            case 7: handle_report(session);    break;
            case 8:
                printf("\n[FORENSIX] Closing open evidence handles and exiting.\n");
                ev_close(&session->ev);
                return;
            default:
                printf("\n[ERROR] Invalid menu option. Enter a number from 1 to 8.\n");
                break;
        }
    }

    ev_close(&session->ev);
}
