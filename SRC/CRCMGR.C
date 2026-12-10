/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\CRCMGR.C
 * Owner: Member 5 (Integrity Verification Engine)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Reflected CRC-16/ARC (0xA001) C reference and chunked 4KB file
 *          integrity verification manager (read-only).
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "ASMAPI.H"
#include "INTEGRTY.H"

/* Shared static 4KB chunk buffer in DGROUP (never on 16-bit DOS stack) */
static BYTE g_crc_buf[CHUNK_SIZE];

WORD c_crc16_update(WORD init_crc, const BYTE *buf, WORD len)
{
    WORD crc;
    WORD i;
    BYTE bit;

    if (buf == NULL || len == 0U) {
        return init_crc;
    }

    crc = init_crc;
    for (i = 0U; i < len; i++) {
        crc ^= (WORD)buf[i];
        for (bit = 0U; bit < 8U; bit++) {
            if ((crc & 1U) != 0U) {
                crc = (WORD)((crc >> 1) ^ CRC16_ARC_POLY);
            } else {
                crc = (WORD)(crc >> 1);
            }
        }
    }

    return crc;
}

int crc16_evidence(EvidenceCtx *ctx, WORD *out_crc, int use_asm)
{
    DWORD file_size;
    DWORD offset;
    WORD  got;
    WORD  crc;

    if (ctx == NULL || !ev_is_open(ctx)) {
        return FX_ERR_NOT_LOAD;
    }

    if (out_crc == NULL) {
        return FX_ERR_ARG;
    }

    file_size = ev_get_size(ctx);
    crc = CRC16_ARC_INIT;
    offset = 0UL;

    while (offset < file_size) {
        got = ev_read_chunk(ctx, offset, g_crc_buf, CHUNK_SIZE);
        if (got == 0U) {
            break;
        }

        if (use_asm) {
            crc = asm_crc16_update(crc, g_crc_buf, got);
        } else {
            crc = c_crc16_update(crc, g_crc_buf, got);
        }

        offset += (DWORD)got;
    }

    *out_crc = crc;
    return FX_OK;
}

int crc16_file(const char *path, WORD *out_crc, int use_asm)
{
    FILE  *fp;
    size_t got;
    WORD   crc;

    if (path == NULL || path[0] == '\0' || out_crc == NULL) {
        return FX_ERR_ARG;
    }

    fp = fopen(path, "rb");
    if (fp == NULL) {
        return FX_ERR_OPEN;
    }

    crc = CRC16_ARC_INIT;
    for (;;) {
        got = fread(g_crc_buf, 1U, (size_t)CHUNK_SIZE, fp);
        if (got == 0U) {
            break;
        }

        if (use_asm) {
            crc = asm_crc16_update(crc, g_crc_buf, (WORD)got);
        } else {
            crc = c_crc16_update(crc, g_crc_buf, (WORD)got);
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        return FX_ERR_IO;
    }

    fclose(fp);
    *out_crc = crc;
    return FX_OK;
}

int crc16_compare(WORD crc_a, WORD crc_b)
{
    return (crc_a == crc_b) ? 1 : 0;
}

void crc16_print_report(const char *label, WORD crc_val, int used_asm)
{
    printf("-----------------------------------------------------------------------------\n");
    printf(" INTEGRITY CHECKSUM (CRC-16/ARC, Reflected Poly 0xA001, Init 0x0000)\n");
    printf("-----------------------------------------------------------------------------\n");
    printf(" Target   : %s\n", (label != NULL) ? label : "(unnamed)");
    printf(" Engine   : %s\n",
           used_asm ? "8086 MASM (CRC16.ASM)" : "C Reference");
    printf(" CRC-16   : 0x%04X\n", (unsigned int)crc_val);
    printf(" Notice   : Detects accidental corruption/change ONLY (non-cryptographic).\n");
    printf("-----------------------------------------------------------------------------\n");
}

void crc16_print_compare(
    const char *label_a,
    WORD        crc_a,
    const char *label_b,
    WORD        crc_b)
{
    int match;

    match = crc16_compare(crc_a, crc_b);
    printf("-----------------------------------------------------------------------------\n");
    printf(" CRC-16/ARC INTEGRITY COMPARISON\n");
    printf("-----------------------------------------------------------------------------\n");
    printf(" File A : %-40s -> 0x%04X\n",
           (label_a != NULL) ? label_a : "(A)", (unsigned int)crc_a);
    printf(" File B : %-40s -> 0x%04X\n",
           (label_b != NULL) ? label_b : "(B)", (unsigned int)crc_b);
    printf(" Result : %s\n",
           match ? "MATCH (Identical CRC-16/ARC)" :
                   "MISMATCH (Data differs / corruption detected)");
    printf(" Notice : Non-cryptographic accidental corruption check only.\n");
    printf("-----------------------------------------------------------------------------\n");
}
