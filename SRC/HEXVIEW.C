/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\HEXVIEW.C
 * Owner: Member 2 (Evidence Manager & Hex Analyzer)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Hexadecimal & ASCII evidence inspector and chunked byte search.
 *          Accesses evidence strictly via INCLUDE\EVIDENCE.H.
 * ========================================================================= */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "HEXVIEW.H"

/* Static buffers in DGROUP to avoid overflowing the 16-bit DOS stack */
static BYTE g_page_buf[HEX_PAGE_SIZE];
static BYTE g_search_buf[CHUNK_SIZE];

static void print_hex_row(DWORD row_offset, const BYTE *row, WORD row_len)
{
    WORD i;
    BYTE ch;

    /* 10 chars: "00000000: " */
    printf("%08lX: ", row_offset);

    /* 49 chars: 8 bytes (24) + gap (1) + 8 bytes (24) */
    for (i = 0U; i < HEX_ROW_BYTES; i++) {
        if (i < row_len) {
            printf("%02X ", (unsigned int)row[i]);
        } else {
            printf("   ");
        }
        if (i == 7U) {
            putchar(' ');
        }
    }

    /* 18 chars: "|" + 16 ASCII/padding chars + "|" -> total 77 chars (<=79) */
    putchar('|');
    for (i = 0U; i < HEX_ROW_BYTES; i++) {
        if (i < row_len) {
            ch = row[i];
            if (ch >= 0x20U && ch <= 0x7EU) {
                putchar((int)ch);
            } else {
                putchar('.');
            }
        } else {
            putchar(' ');
        }
    }
    printf("|\n");
}

int hex_dump_range(EvidenceCtx *ctx, DWORD start_offset, WORD num_bytes)
{
    DWORD file_size;
    DWORD cur_off;
    WORD  remaining;
    WORD  to_fetch;
    WORD  got;
    WORD  pos;
    WORD  row_len;

    if (ctx == NULL || !ev_is_open(ctx)) {
        return FX_ERR_NOT_LOAD;
    }

    if (num_bytes == 0U) {
        return FX_ERR_ARG;
    }

    file_size = ev_get_size(ctx);
    if (file_size == 0UL || start_offset >= file_size) {
        return FX_ERR_EOF;
    }

    printf("Offset    00 01 02 03 04 05 06 07  08 09 0A 0B 0C 0D 0E 0F |0123456789ABCDEF|\n");
    printf("-----------------------------------------------------------------------------\n");

    cur_off = start_offset;
    remaining = num_bytes;

    while (remaining > 0U && cur_off < file_size) {
        to_fetch = (remaining > HEX_PAGE_SIZE) ? HEX_PAGE_SIZE : remaining;
        got = ev_read_chunk(ctx, cur_off, g_page_buf, to_fetch);
        if (got == 0U) {
            break;
        }

        pos = 0U;
        while (pos < got) {
            row_len = got - pos;
            if (row_len > HEX_ROW_BYTES) {
                row_len = HEX_ROW_BYTES;
            }
            print_hex_row(cur_off + (DWORD)pos, g_page_buf + pos, row_len);
            pos = (WORD)(pos + row_len);
        }

        cur_off += (DWORD)got;
        remaining = (WORD)(remaining - got);
    }

    return FX_OK;
}

int hex_search_bytes(
    EvidenceCtx *ctx,
    DWORD        start_offset,
    const BYTE  *pattern,
    WORD         pat_len,
    DWORD       *found_offset)
{
    DWORD file_size;
    DWORD base_off;
    WORD  overlap;
    WORD  valid_len;
    WORD  limit;
    WORD  i;
    WORD  next_req;
    WORD  got;

    if (ctx == NULL || !ev_is_open(ctx)) {
        return FX_ERR_NOT_LOAD;
    }

    if (pattern == NULL || found_offset == NULL ||
        pat_len == 0U || pat_len > HEX_MAX_SEARCH_PAT) {
        return FX_ERR_ARG;
    }

    file_size = ev_get_size(ctx);
    if (start_offset >= file_size) {
        return 0;
    }

    if ((file_size - start_offset) < (DWORD)pat_len) {
        return 0;
    }

    overlap = (WORD)(pat_len - 1U);
    base_off = start_offset;
    valid_len = ev_read_chunk(ctx, base_off, g_search_buf, CHUNK_SIZE);

    while (valid_len >= pat_len) {
        limit = (WORD)(valid_len - pat_len);
        for (i = 0U; i <= limit; i++) {
            if (g_search_buf[i] == pattern[0] &&
                (pat_len == 1U ||
                 memcmp(g_search_buf + i, pattern, (size_t)pat_len) == 0)) {
                *found_offset = base_off + (DWORD)i;
                return 1;
            }
        }

        if (valid_len < CHUNK_SIZE) {
            break;
        }

        /* Slide overlap window to detect patterns crossing 4KB boundaries */
        if (overlap > 0U) {
            memmove(g_search_buf,
                    g_search_buf + (valid_len - overlap),
                    (size_t)overlap);
        }

        base_off += (DWORD)(valid_len - overlap);
        next_req = (WORD)(CHUNK_SIZE - overlap);
        got = ev_read_chunk(ctx,
                            base_off + (DWORD)overlap,
                            g_search_buf + overlap,
                            next_req);
        if (got == 0U) {
            break;
        }

        valid_len = (WORD)(overlap + got);
    }

    return 0;
}

static int hex_nibble(int ch)
{
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'A' && ch <= 'F') {
        return (ch - 'A') + 10;
    }
    if (ch >= 'a' && ch <= 'f') {
        return (ch - 'a') + 10;
    }
    return -1;
}

static int parse_hex_pattern(const char *str, BYTE *out, WORD max_len)
{
    WORD count;
    int  hi;
    int  lo;

    count = 0U;
    while (*str != '\0') {
        while (*str == ' ' || *str == '\t' || *str == '\r' || *str == '\n') {
            str++;
        }
        if (*str == '\0') {
            break;
        }
        if (count >= max_len) {
            return -1;
        }
        hi = hex_nibble((unsigned char)*str);
        if (hi < 0) {
            return -1;
        }
        str++;
        lo = hex_nibble((unsigned char)*str);
        if (lo < 0) {
            return -1;
        }
        str++;
        out[count] = (BYTE)((hi << 4) | lo);
        count++;
    }

    return (int)count;
}

void hex_interactive_viewer(EvidenceCtx *ctx)
{
    DWORD file_size;
    DWORD offset;
    DWORD target;
    DWORD match_off;
    char  line[80];
    char *endp;
    BYTE  pat[HEX_MAX_SEARCH_PAT];
    int   pat_len;
    int   found;
    int   cmd;

    if (ctx == NULL || !ev_is_open(ctx)) {
        printf("[HEXVIEW] No evidence file is currently loaded.\n");
        return;
    }

    file_size = ev_get_size(ctx);
    if (file_size == 0UL) {
        printf("[HEXVIEW] Evidence file is empty (0 bytes).\n");
        return;
    }

    offset = 0UL;

    for (;;) {
        printf("\n[HEXVIEW] File Size: %lu (0x%08lX) | View Offset: 0x%08lX\n",
               file_size, file_size, offset);
        hex_dump_range(ctx, offset, HEX_PAGE_SIZE);
        printf("[N]ext  [P]rev  [G]oto  [S]earch hex  [Q]uit > ");

        if (fgets(line, (int)sizeof(line), stdin) == NULL) {
            break;
        }

        cmd = toupper((unsigned char)line[0]);
        if (cmd == 'Q') {
            break;
        } else if (cmd == 'N') {
            if (offset + (DWORD)HEX_PAGE_SIZE < file_size) {
                offset += (DWORD)HEX_PAGE_SIZE;
            } else {
                printf("[HEXVIEW] Already at end of file.\n");
            }
        } else if (cmd == 'P') {
            if (offset >= (DWORD)HEX_PAGE_SIZE) {
                offset -= (DWORD)HEX_PAGE_SIZE;
            } else {
                offset = 0UL;
            }
        } else if (cmd == 'G') {
            printf("Enter offset (decimal or 0xHEX): ");
            if (fgets(line, (int)sizeof(line), stdin) != NULL) {
                target = strtoul(line, &endp, 0);
                if (endp == line) {
                    printf("[HEXVIEW] Invalid offset input.\n");
                } else if (target >= file_size) {
                    printf("[HEXVIEW] Offset 0x%08lX exceeds file size.\n",
                           target);
                } else {
                    offset = target;
                }
            }
        } else if (cmd == 'S') {
            printf("Enter hex bytes (e.g. FF D8 FF, max %u bytes): ",
                   (unsigned int)HEX_MAX_SEARCH_PAT);
            if (fgets(line, (int)sizeof(line), stdin) != NULL) {
                pat_len = parse_hex_pattern(line, pat, HEX_MAX_SEARCH_PAT);
                if (pat_len <= 0) {
                    printf("[HEXVIEW] Invalid hex byte sequence.\n");
                } else {
                    found = hex_search_bytes(ctx, offset, pat,
                                             (WORD)pat_len, &match_off);
                    if (found == 1) {
                        printf("[HEXVIEW] Pattern found at 0x%08lX (%lu).\n",
                               match_off, match_off);
                        offset = match_off;
                    } else {
                        printf("[HEXVIEW] Pattern not found from 0x%08lX.\n",
                               offset);
                    }
                }
            }
        } else {
            printf("[HEXVIEW] Unknown command. Use N, P, G, S, or Q.\n");
        }
    }
}
