/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\EVIDENCE.C
 * Owner: Member 2 (Evidence Manager & Hex Analyzer)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Single read-only ("rb") evidence gateway with 32-bit offsets
 *          and 4,096-byte chunked I/O discipline.
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "EVIDENCE.H"

int ev_open(EvidenceCtx *ctx, const char *path)
{
    FILE *fp;
    long  end_pos;
    WORD  path_len;

    if (ctx == NULL || path == NULL) {
        return FX_ERR_ARG;
    }

    path_len = (WORD)strlen(path);
    if (path_len == 0U || path_len >= (WORD)MAX_PATH_LEN) {
        return FX_ERR_ARG;
    }

    /* Close any previously open handle before opening a new file */
    if (ctx->is_open && ctx->fp != NULL) {
        ev_close(ctx);
    } else {
        memset(ctx, 0, sizeof(EvidenceCtx));
    }

    /* Strictly read-only binary mode: NEVER open evidence for writing */
    fp = fopen(path, "rb");
    if (fp == NULL) {
        memset(ctx, 0, sizeof(EvidenceCtx));
        return FX_ERR_OPEN;
    }

    /* Determine 32-bit file size via fseek/ftell */
    if (fseek(fp, 0L, SEEK_END) != 0) {
        fclose(fp);
        memset(ctx, 0, sizeof(EvidenceCtx));
        return FX_ERR_IO;
    }

    end_pos = ftell(fp);
    if (end_pos < 0L) {
        fclose(fp);
        memset(ctx, 0, sizeof(EvidenceCtx));
        return FX_ERR_IO;
    }

    /* Rewind cleanly to offset 0 */
    if (fseek(fp, 0L, SEEK_SET) != 0) {
        fclose(fp);
        memset(ctx, 0, sizeof(EvidenceCtx));
        return FX_ERR_IO;
    }

    ctx->fp = fp;
    strcpy(ctx->path, path);
    ctx->file_size = (DWORD)end_pos;
    ctx->current_offset = 0UL;
    ctx->is_open = 1;

    return FX_OK;
}

void ev_close(EvidenceCtx *ctx)
{
    if (ctx == NULL) {
        return;
    }

    if (ctx->fp != NULL) {
        fclose(ctx->fp);
    }

    memset(ctx, 0, sizeof(EvidenceCtx));
}

WORD ev_read_chunk(EvidenceCtx *ctx, DWORD offset, BYTE *buf, WORD size)
{
    DWORD  remaining;
    WORD   to_read;
    size_t got;

    if (ctx == NULL || !ctx->is_open || ctx->fp == NULL) {
        return 0U;
    }

    if (buf == NULL || size == 0U) {
        return 0U;
    }

    /* Safely handle empty files and reads at or beyond EOF */
    if (offset >= ctx->file_size) {
        return 0U;
    }

    /* Guard against signed 32-bit fseek overflow */
    if (offset > 2147483647UL) {
        return 0U;
    }

    remaining = ctx->file_size - offset;
    if (remaining < (DWORD)size) {
        to_read = (WORD)remaining;
    } else {
        to_read = size;
    }

    if (fseek(ctx->fp, (long)offset, SEEK_SET) != 0) {
        return 0U;
    }

    got = fread(buf, 1U, (size_t)to_read, ctx->fp);
    ctx->current_offset = offset + (DWORD)got;

    return (WORD)got;
}

int ev_is_open(const EvidenceCtx *ctx)
{
    if (ctx == NULL) {
        return 0;
    }
    return (ctx->is_open && ctx->fp != NULL) ? 1 : 0;
}

DWORD ev_get_size(const EvidenceCtx *ctx)
{
    if (!ev_is_open(ctx)) {
        return 0UL;
    }
    return ctx->file_size;
}

void ev_print_metadata(const EvidenceCtx *ctx)
{
    DWORD chunks;

    if (!ev_is_open(ctx)) {
        printf("[EVIDENCE] No evidence file currently loaded.\n");
        return;
    }

    chunks = (ctx->file_size + (DWORD)CHUNK_SIZE - 1UL) / (DWORD)CHUNK_SIZE;

    printf("------------------------------------------------------------\n");
    printf(" EVIDENCE METADATA (READ-ONLY GATEWAY)\n");
    printf("------------------------------------------------------------\n");
    printf(" File Path      : %s\n", ctx->path);
    printf(" Access Mode    : Read-Only Binary (\"rb\")\n");
    printf(" File Size      : %lu bytes (0x%08lX)\n",
           ctx->file_size, ctx->file_size);
    printf(" 4KB Chunks     : %lu\n", chunks);
    printf(" Current Offset : %lu (0x%08lX)\n",
           ctx->current_offset, ctx->current_offset);
    printf("------------------------------------------------------------\n");
}
