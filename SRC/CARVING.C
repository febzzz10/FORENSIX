/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\CARVING.C
 * Owner: Member 4 (File Carving & Recovery)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Contiguous BMP, JPEG, and PDF structural validation and
 *          4KB-chunked streaming recovery into RECOVER\.
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "ASMAPI.H"
#include "CARVING.H"

/* Shared static 4KB buffer in DGROUP (never allocated on 16-bit stack) */
static BYTE g_carve_buf[CHUNK_SIZE];

static WORD read_u16_le(const BYTE *p)
{
    return (WORD)((WORD)p[0] | ((WORD)p[1] << 8));
}

static DWORD read_u32_le(const BYTE *p)
{
    return ((DWORD)p[0]) |
           ((DWORD)p[1] << 8) |
           ((DWORD)p[2] << 16) |
           ((DWORD)p[3] << 24);
}

/* Chunked forward footer scan reusing 8086 MASM asm_find_signature()
 * with 16-byte sliding overlap so footers crossing 4KB boundaries match. */
static int find_footer_asm(
    EvidenceCtx *ctx,
    DWORD        search_start,
    DWORD        max_end,
    BYTE        *footer,
    WORD         footer_len,
    DWORD       *found_off)
{
    DWORD base_off;
    DWORD remaining;
    WORD  req;
    WORD  valid_len;
    WORD  got;
    int   rel;

    if (search_start >= max_end) {
        return 0;
    }

    base_off = search_start;
    remaining = max_end - base_off;
    req = (remaining < (DWORD)CHUNK_SIZE) ? (WORD)remaining : CHUNK_SIZE;
    valid_len = ev_read_chunk(ctx, base_off, g_carve_buf, req);

    while (valid_len >= footer_len) {
        rel = asm_find_signature(g_carve_buf, valid_len, footer, footer_len);
        if (rel >= 0) {
            *found_off = base_off + (DWORD)rel;
            return 1;
        }

        if (valid_len < CHUNK_SIZE) {
            break;
        }

        if ((base_off + (DWORD)valid_len) >= max_end) {
            break;
        }

        memmove(g_carve_buf,
                g_carve_buf + (CHUNK_SIZE - OVERLAP_SIZE),
                (size_t)OVERLAP_SIZE);
        base_off += (DWORD)(CHUNK_SIZE - OVERLAP_SIZE);

        if ((base_off + (DWORD)OVERLAP_SIZE) >= max_end) {
            break;
        }

        remaining = max_end - (base_off + (DWORD)OVERLAP_SIZE);
        req = (WORD)(CHUNK_SIZE - OVERLAP_SIZE);
        if (remaining < (DWORD)req) {
            req = (WORD)remaining;
        }

        got = ev_read_chunk(ctx,
                            base_off + (DWORD)OVERLAP_SIZE,
                            g_carve_buf + OVERLAP_SIZE,
                            req);
        if (got == 0U) {
            break;
        }

        valid_len = (WORD)(OVERLAP_SIZE + got);
    }

    return 0;
}

static int validate_bmp(EvidenceCtx *ctx, DWORD start_off, DWORD *out_size)
{
    BYTE  hdr[54];
    DWORD ev_size;
    DWORD bf_size;
    DWORD bf_off_bits;
    DWORD bi_size;
    DWORD bi_width;
    DWORD bi_height;
    WORD  bf_res1;
    WORD  bf_res2;
    WORD  bi_planes;
    WORD  bi_bpp;

    ev_size = ev_get_size(ctx);
    if (start_off > ev_size || (ev_size - start_off) < 54UL) {
        return CARVE_INVALID_HDR;
    }

    if (ev_read_chunk(ctx, start_off, hdr, 54U) != 54U) {
        return CARVE_INVALID_HDR;
    }

    if (hdr[0] != 0x42U || hdr[1] != 0x4DU) {
        return CARVE_INVALID_HDR;
    }

    bf_size     = read_u32_le(hdr + 2);
    bf_res1     = read_u16_le(hdr + 6);
    bf_res2     = read_u16_le(hdr + 8);
    bf_off_bits = read_u32_le(hdr + 10);
    bi_size     = read_u32_le(hdr + 14);
    bi_width    = read_u32_le(hdr + 18);
    bi_height   = read_u32_le(hdr + 22);
    bi_planes   = read_u16_le(hdr + 26);
    bi_bpp      = read_u16_le(hdr + 28);

    if (bf_res1 != 0U || bf_res2 != 0U) {
        return CARVE_INVALID_HDR;
    }
    if (bf_size < 54UL || bf_size > CARVE_MAX_BMP_SIZE) {
        return CARVE_INVALID_HDR;
    }
    if (bf_size > (ev_size - start_off)) {
        return CARVE_INVALID_HDR;
    }
    if (bf_off_bits < 54UL || bf_off_bits >= bf_size) {
        return CARVE_INVALID_HDR;
    }
    if (bi_size != 40UL && bi_size != 52UL && bi_size != 56UL &&
        bi_size != 108UL && bi_size != 124UL) {
        return CARVE_INVALID_HDR;
    }
    if (bi_width == 0UL || bi_width > 32768UL || bi_height == 0UL) {
        return CARVE_INVALID_HDR;
    }
    if (bi_planes != 1U) {
        return CARVE_INVALID_HDR;
    }
    if (bi_bpp != 1U && bi_bpp != 4U && bi_bpp != 8U &&
        bi_bpp != 16U && bi_bpp != 24U && bi_bpp != 32U) {
        return CARVE_INVALID_HDR;
    }

    *out_size = bf_size;
    return CARVE_OK;
}

static int validate_jpeg(EvidenceCtx *ctx, DWORD start_off, DWORD *out_size)
{
    BYTE  hdr[4];
    BYTE  eoi[2];
    BYTE  m;
    DWORD ev_size;
    DWORD max_end;
    DWORD eoi_off;

    ev_size = ev_get_size(ctx);
    if (start_off > ev_size || (ev_size - start_off) < 4UL) {
        return CARVE_INVALID_HDR;
    }

    if (ev_read_chunk(ctx, start_off, hdr, 4U) != 4U) {
        return CARVE_INVALID_HDR;
    }

    if (hdr[0] != 0xFFU || hdr[1] != 0xD8U || hdr[2] != 0xFFU) {
        return CARVE_INVALID_HDR;
    }

    m = hdr[3];
    if (!((m >= 0xE0U && m <= 0xEFU) ||
          m == 0xDBU || m == 0xC0U || m == 0xC2U ||
          m == 0xC4U || m == 0xFEU)) {
        return CARVE_INVALID_HDR;
    }

    max_end = ev_size;
    if ((ev_size - start_off) > CARVE_MAX_JPEG_SIZE) {
        max_end = start_off + CARVE_MAX_JPEG_SIZE;
    }

    eoi[0] = 0xFFU;
    eoi[1] = 0xD9U;
    if (!find_footer_asm(ctx, start_off + 3UL, max_end, eoi, 2U, &eoi_off)) {
        return CARVE_TRUNCATED;
    }

    *out_size = (eoi_off + 2UL) - start_off;
    return CARVE_OK;
}

static int validate_pdf(EvidenceCtx *ctx, DWORD start_off, DWORD *out_size)
{
    BYTE  hdr[8];
    BYTE  eof_sig[5];
    BYTE  tail[2];
    DWORD ev_size;
    DWORD max_end;
    DWORD eof_off;
    DWORD end_off;
    WORD  tail_got;

    ev_size = ev_get_size(ctx);
    if (start_off > ev_size || (ev_size - start_off) < 10UL) {
        return CARVE_INVALID_HDR;
    }

    if (ev_read_chunk(ctx, start_off, hdr, 8U) != 8U) {
        return CARVE_INVALID_HDR;
    }

    if (hdr[0] != '%' || hdr[1] != 'P' || hdr[2] != 'D' ||
        hdr[3] != 'F' || hdr[4] != '-') {
        return CARVE_INVALID_HDR;
    }

    if ((hdr[5] != '1' && hdr[5] != '2') || hdr[6] != '.' ||
        hdr[7] < '0' || hdr[7] > '9') {
        return CARVE_INVALID_HDR;
    }

    max_end = ev_size;
    if ((ev_size - start_off) > CARVE_MAX_PDF_SIZE) {
        max_end = start_off + CARVE_MAX_PDF_SIZE;
    }

    eof_sig[0] = '%'; eof_sig[1] = '%'; eof_sig[2] = 'E';
    eof_sig[3] = 'O'; eof_sig[4] = 'F';

    if (!find_footer_asm(ctx, start_off + 5UL, max_end, eof_sig, 5U, &eof_off)) {
        return CARVE_TRUNCATED;
    }

    end_off = eof_off + 5UL;
    if (end_off < max_end) {
        tail_got = ev_read_chunk(ctx, end_off, tail, 2U);
        if (tail_got >= 2U && tail[0] == '\r' && tail[1] == '\n') {
            end_off += 2UL;
        } else if (tail_got >= 1U && (tail[0] == '\n' || tail[0] == '\r')) {
            end_off += 1UL;
        }
    }

    *out_size = end_off - start_off;
    return CARVE_OK;
}

static int stream_carve_to_file(
    EvidenceCtx *ctx,
    DWORD        start_off,
    DWORD        total_size,
    const char  *out_path)
{
    FILE  *out_fp;
    DWORD  remaining;
    DWORD  cur_off;
    WORD   chunk_req;
    WORD   got;
    size_t written;

    out_fp = fopen(out_path, "wb");
    if (out_fp == NULL) {
        return CARVE_IO_ERR;
    }

    cur_off = start_off;
    remaining = total_size;

    while (remaining > 0UL) {
        chunk_req = (remaining > (DWORD)CHUNK_SIZE) ? CHUNK_SIZE : (WORD)remaining;
        got = ev_read_chunk(ctx, cur_off, g_carve_buf, chunk_req);
        if (got != chunk_req) {
            fclose(out_fp);
            remove(out_path);
            return CARVE_IO_ERR;
        }

        written = fwrite(g_carve_buf, 1U, (size_t)got, out_fp);
        if (written != (size_t)got) {
            fclose(out_fp);
            remove(out_path);
            return CARVE_IO_ERR;
        }

        cur_off += (DWORD)got;
        remaining -= (DWORD)got;
    }

    if (fclose(out_fp) != 0) {
        remove(out_path);
        return CARVE_IO_ERR;
    }

    return CARVE_OK;
}

static const char *fmt_extension(BYTE fmt_id)
{
    switch (fmt_id) {
        case FMT_BMP: return "BMP";
        case FMT_JPG: return "JPG";
        case FMT_PDF: return "PDF";
        default:      return "BIN";
    }
}

const char *carve_status_name(int status)
{
    switch (status) {
        case CARVE_OK:          return "CARVE_OK";
        case CARVE_INVALID_HDR: return "CARVE_INVALID_HDR";
        case CARVE_TRUNCATED:   return "CARVE_TRUNCATED";
        case CARVE_UNSUPPORTED: return "CARVE_UNSUPPORTED";
        case CARVE_IO_ERR:      return "CARVE_IO_ERR";
        default:                return "CARVE_UNKNOWN";
    }
}

int carve_single_candidate(
    EvidenceCtx      *ctx,
    const ScanResult *cand,
    WORD              seq_num,
    CarveRecord      *out_rec)
{
    DWORD carved_size;
    int   status;

    if (ctx == NULL || !ev_is_open(ctx) || cand == NULL || out_rec == NULL) {
        return CARVE_IO_ERR;
    }

    memset(out_rec, 0, sizeof(CarveRecord));
    out_rec->start_offset = cand->offset;
    out_rec->fmt_id       = cand->fmt_id;
    out_rec->carved_size  = 0UL;
    out_rec->stage        = STAGE_CANDIDATE;

    carved_size = 0UL;

    if (cand->fmt_id == FMT_BMP) {
        status = validate_bmp(ctx, cand->offset, &carved_size);
    } else if (cand->fmt_id == FMT_JPG) {
        status = validate_jpeg(ctx, cand->offset, &carved_size);
    } else if (cand->fmt_id == FMT_PDF) {
        status = validate_pdf(ctx, cand->offset, &carved_size);
    } else {
        status = CARVE_UNSUPPORTED;
    }

    if (status != CARVE_OK) {
        out_rec->stage = STAGE_REJECTED;
        strcpy(out_rec->out_path, carve_status_name(status));
        return status;
    }

    /* Structural validation succeeded */
    out_rec->stage = STAGE_VALIDATED;
    out_rec->carved_size = carved_size;

    sprintf(out_rec->out_path, "RECOVER\\REC_%04u.%s",
            (unsigned int)seq_num, fmt_extension(cand->fmt_id));

    status = stream_carve_to_file(ctx, cand->offset, carved_size,
                                  out_rec->out_path);
    if (status != CARVE_OK) {
        out_rec->stage = STAGE_REJECTED;
        out_rec->carved_size = 0UL;
        strcpy(out_rec->out_path, carve_status_name(status));
        return status;
    }

    out_rec->stage = STAGE_RECOVERED;
    return CARVE_OK;
}

int carve_candidates(
    EvidenceCtx      *ctx,
    const ScanResult *results,
    WORD              count,
    CarveSummary     *summary)
{
    WORD i;
    WORD rec_idx;
    WORD seq_num;
    int  status;
    CarveRecord temp_rec;

    if (ctx == NULL || !ev_is_open(ctx)) {
        return FX_ERR_NOT_LOAD;
    }

    if (summary == NULL || (count > 0U && results == NULL)) {
        return FX_ERR_ARG;
    }

    memset(summary, 0, sizeof(CarveSummary));
    summary->total_candidates = count;
    rec_idx = 0U;
    seq_num = 1U;

    for (i = 0U; i < count; i++) {
        status = carve_single_candidate(ctx, &results[i], seq_num, &temp_rec);
        if (status == CARVE_OK) {
            summary->validated_count++;
            summary->recovered_count++;
            seq_num++;
        } else {
            summary->rejected_count++;
        }

        if (rec_idx < MAX_CARVE_RECS) {
            summary->records[rec_idx] = temp_rec;
            rec_idx++;
        }
    }

    return FX_OK;
}

void carve_print_summary(const CarveSummary *summary)
{
    WORD i;
    WORD shown;

    if (summary == NULL) {
        return;
    }

    printf("-----------------------------------------------------------------------------\n");
    printf(" FILE CARVING & RECOVERY SUMMARY (Contiguous BMP / JPEG / PDF -> RECOVER\\)\n");
    printf("-----------------------------------------------------------------------------\n");
    printf(" Candidates: %u | Validated: %u | Recovered: %u | Rejected: %u\n",
           (unsigned int)summary->total_candidates,
           (unsigned int)summary->validated_count,
           (unsigned int)summary->recovered_count,
           (unsigned int)summary->rejected_count);
    printf("-----------------------------------------------------------------------------\n");

    shown = summary->total_candidates;
    if (shown > MAX_CARVE_RECS) {
        shown = MAX_CARVE_RECS;
    }

    if (shown == 0U) {
        printf(" No signature candidates to carve.\n");
        printf("-----------------------------------------------------------------------------\n");
        return;
    }

    printf(" #   Fmt  Offset     Size     Stage      Output / Reason\n");
    printf(" --- ---- ---------- -------- ---------- ------------------------------------\n");
    for (i = 0U; i < shown; i++) {
        printf(" %-3u %-4s 0x%08lX %-8lu %-10s %s\n",
               (unsigned int)(i + 1U),
               sig_format_name(summary->records[i].fmt_id),
               summary->records[i].start_offset,
               summary->records[i].carved_size,
               (summary->records[i].stage == STAGE_RECOVERED) ? "RECOVERED" : "REJECTED",
               summary->records[i].out_path);
    }
    printf("-----------------------------------------------------------------------------\n");
}
