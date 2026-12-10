/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\SIGSCAN.C
 * Owner: Member 3 (8086 MASM Signature Scanner)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Chunked binary signature scanner orchestrator with C reference
 *          and 8086 MASM (SCANNER.ASM) backend.
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "ASMAPI.H"
#include "SCANNER.H"

#define SIG_DB_COUNT 5U

typedef struct {
    BYTE fmt_id;
    WORD sig_len;
    BYTE bytes[8];
} SigDef;

static SigDef g_sig_db[SIG_DB_COUNT] = {
    { FMT_BMP, 2U, { 0x42, 0x4D, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { FMT_JPG, 3U, { 0xFF, 0xD8, 0xFF, 0x00, 0x00, 0x00, 0x00, 0x00 } },
    { FMT_PDF, 5U, { 0x25, 0x50, 0x44, 0x46, 0x2D, 0x00, 0x00, 0x00 } },
    { FMT_PNG, 8U, { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A } },
    { FMT_ZIP, 4U, { 0x50, 0x4B, 0x03, 0x04, 0x00, 0x00, 0x00, 0x00 } }
};

/* Static 4KB chunk buffer in DGROUP (never placed on 16-bit DOS stack) */
static BYTE g_scan_buf[CHUNK_SIZE];

int c_find_signature(
    BYTE *buffer,
    WORD  length,
    BYTE *signature,
    WORD  signature_length)
{
    WORD limit;
    WORD i;
    WORD j;
    BYTE first;

    if (buffer == NULL || signature == NULL) {
        return -1;
    }
    if (length == 0U || length > ASM_MAX_BUF_LEN) {
        return -1;
    }
    if (signature_length == 0U || signature_length > length) {
        return -1;
    }

    limit = (WORD)(length - signature_length);
    first = signature[0];

    for (i = 0U; i <= limit; i++) {
        if (buffer[i] == first) {
            for (j = 1U; j < signature_length; j++) {
                if (buffer[i + j] != signature[j]) {
                    break;
                }
            }
            if (j == signature_length) {
                return (int)i;
            }
        }
    }

    return -1;
}

static int already_recorded(
    const ScanResult *results,
    WORD              count,
    DWORD             offset,
    BYTE              fmt_id)
{
    WORD i;

    for (i = 0U; i < count; i++) {
        if (results[i].offset == offset && results[i].fmt_id == fmt_id) {
            return 1;
        }
    }
    return 0;
}

static void sort_results_by_offset(ScanResult *results, WORD count)
{
    WORD i;
    WORD j;
    ScanResult key;

    for (i = 1U; i < count; i++) {
        key = results[i];
        j = i;
        while (j > 0U &&
               (results[j - 1U].offset > key.offset ||
                (results[j - 1U].offset == key.offset &&
                 results[j - 1U].fmt_id > key.fmt_id))) {
            results[j] = results[j - 1U];
            j--;
        }
        results[j] = key;
    }
}

int scan_evidence_signatures(
    EvidenceCtx *ctx,
    ScanResult  *results,
    WORD         max_results,
    int          use_asm,
    WORD        *out_count)
{
    DWORD file_size;
    DWORD base_off;
    DWORD abs_off;
    WORD  valid_len;
    WORD  got;
    WORD  count;
    WORD  s;
    WORD  pos;
    int   rel;

    if (out_count != NULL) {
        *out_count = 0U;
    }

    if (ctx == NULL || !ev_is_open(ctx)) {
        return FX_ERR_NOT_LOAD;
    }

    if (results == NULL || max_results == 0U || out_count == NULL) {
        return FX_ERR_ARG;
    }

    file_size = ev_get_size(ctx);
    if (file_size == 0UL) {
        *out_count = 0U;
        return FX_OK;
    }

    count = 0U;
    base_off = 0UL;
    valid_len = ev_read_chunk(ctx, 0UL, g_scan_buf, CHUNK_SIZE);

    while (valid_len > 0U) {
        for (s = 0U; s < SIG_DB_COUNT; s++) {
            pos = 0U;
            while (pos < valid_len &&
                   (WORD)(valid_len - pos) >= g_sig_db[s].sig_len) {
                if (use_asm) {
                    rel = asm_find_signature(
                        g_scan_buf + pos,
                        (WORD)(valid_len - pos),
                        g_sig_db[s].bytes,
                        g_sig_db[s].sig_len
                    );
                } else {
                    rel = c_find_signature(
                        g_scan_buf + pos,
                        (WORD)(valid_len - pos),
                        g_sig_db[s].bytes,
                        g_sig_db[s].sig_len
                    );
                }

                if (rel < 0) {
                    break;
                }

                abs_off = base_off + (DWORD)pos + (DWORD)rel;
                if (!already_recorded(results, count, abs_off,
                                      g_sig_db[s].fmt_id)) {
                    if (count < max_results) {
                        results[count].offset = abs_off;
                        results[count].fmt_id = g_sig_db[s].fmt_id;
                        results[count].stage  = STAGE_SIG_DETECTED;
                        count++;
                    }
                }

                pos = (WORD)(pos + (WORD)rel + 1U);
            }
        }

        if (valid_len < CHUNK_SIZE) {
            break;
        }

        /* Slide 16-byte overlap window for cross-chunk signatures */
        memmove(g_scan_buf,
                g_scan_buf + (CHUNK_SIZE - OVERLAP_SIZE),
                (size_t)OVERLAP_SIZE);
        base_off += (DWORD)(CHUNK_SIZE - OVERLAP_SIZE);

        got = ev_read_chunk(ctx,
                            base_off + (DWORD)OVERLAP_SIZE,
                            g_scan_buf + OVERLAP_SIZE,
                            (WORD)(CHUNK_SIZE - OVERLAP_SIZE));
        if (got == 0U) {
            break;
        }

        valid_len = (WORD)(OVERLAP_SIZE + got);
    }

    sort_results_by_offset(results, count);
    *out_count = count;
    return FX_OK;
}

const char *sig_format_name(BYTE fmt_id)
{
    switch (fmt_id) {
        case FMT_BMP: return "BMP";
        case FMT_JPG: return "JPEG";
        case FMT_PDF: return "PDF";
        case FMT_PNG: return "PNG";
        case FMT_ZIP: return "ZIP";
        default:      return "UNKNOWN";
    }
}

void sig_print_results(const ScanResult *results, WORD count, int used_asm)
{
    WORD i;

    printf("------------------------------------------------------------\n");
    printf(" SIGNATURE SCAN RESULTS (Engine: %s)\n",
           used_asm ? "8086 MASM (SCANNER.ASM)" : "C Reference");
    printf(" Note: Hits below are 'Signature Detected' only (unvalidated)\n");
    printf("------------------------------------------------------------\n");

    if (results == NULL || count == 0U) {
        printf(" No known file signatures detected.\n");
        printf("------------------------------------------------------------\n");
        return;
    }

    printf(" #    Format   Hex Offset   Dec Offset   Status\n");
    printf(" ---- -------- ------------ ------------ ------------------\n");
    for (i = 0U; i < count; i++) {
        printf(" %-4u %-8s 0x%08lX   %-12lu Signature Detected\n",
               (unsigned int)(i + 1U),
               sig_format_name(results[i].fmt_id),
               results[i].offset,
               results[i].offset);
    }
    printf("------------------------------------------------------------\n");
    printf(" Total Signatures Detected: %u\n", (unsigned int)count);
}
