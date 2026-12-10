/* =========================================================================
 * FORENSIX - C vs. 8086 MASM Performance Benchmark
 * File: SRC\BENCH.C
 * Owner: Members 3, 5 & 6 (MASM Verification & QA)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Timer: DOS BIOS tick counter via <bios.h> biostime(0, 0L) (~18.2065 Hz)
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include <bios.h>
#include "FORENSIC.H"
#include "ASMAPI.H"
#include "SCANNER.H"
#include "INTEGRTY.H"

#define TICKS_PER_SEC     18.2065
#define SCAN_NOMATCH_ITER 1500U
#define SCAN_MULTI_ITER   1000U
#define CRC_BENCH_ITER    100U

static BYTE g_buf_nomatch[CHUNK_SIZE];
static BYTE g_buf_multi[CHUNK_SIZE];
static BYTE g_buf_crc[CHUNK_SIZE];

static long wait_next_tick(void)
{
    long t0;
    long t1;

    t0 = biostime(0, 0L);
    do {
        t1 = biostime(0, 0L);
    } while (t1 == t0);
    return t1;
}

static void print_row(
    const char *label,
    WORD        iters,
    DWORD       total_bytes,
    long        ticks)
{
    double secs;
    double kbps;

    secs = (double)ticks / TICKS_PER_SEC;
    if (secs > 0.0) {
        kbps = ((double)total_bytes / 1024.0) / secs;
    } else {
        kbps = 0.0;
    }

    printf(" %-26s %6u %10lu %7ld %8.3f %10.1f\n",
           label, (unsigned int)iters, total_bytes, ticks, secs, kbps);
}

int main(void)
{
    BYTE  png_sig[8];
    BYTE  jpg_sig[3];
    WORD  i;
    WORD  pos;
    WORD  hits_c;
    WORD  hits_asm;
    int   res_c;
    int   res_asm;
    WORD  crc_c;
    WORD  crc_asm;
    long  t_start;
    long  ticks_a1_c;
    long  ticks_a1_asm;
    long  ticks_a2_c;
    long  ticks_a2_asm;
    long  ticks_b_c;
    long  ticks_b_asm;
    DWORD bytes_a1;
    DWORD bytes_a2;
    DWORD bytes_b;

    /* Prepare deterministic 4,096-byte benchmark buffers */
    memset(g_buf_nomatch, 0xAA, CHUNK_SIZE);
    memset(g_buf_multi, 0xAA, CHUNK_SIZE);
    for (i = 0U; i < CHUNK_SIZE; i++) {
        g_buf_crc[i] = (BYTE)(((i * 37U) + (i >> 4) + 0x5AU) & 0xFFU);
    }

    png_sig[0] = 0x89; png_sig[1] = 0x50; png_sig[2] = 0x4E; png_sig[3] = 0x47;
    png_sig[4] = 0x0D; png_sig[5] = 0x0A; png_sig[6] = 0x1A; png_sig[7] = 0x0A;

    jpg_sig[0] = 0xFF; jpg_sig[1] = 0xD8; jpg_sig[2] = 0xFF;

    /* Embed 8 JPEG signatures every 512 bytes in g_buf_multi */
    for (pos = 256U; pos < CHUNK_SIZE; pos = (WORD)(pos + 512U)) {
        g_buf_multi[pos]     = 0xFF;
        g_buf_multi[pos + 1] = 0xD8;
        g_buf_multi[pos + 2] = 0xFF;
    }

    printf("=============================================================================\n");
    printf(" FORENSIX Phase 7 Benchmark: Turbo C 3.0 (-ms) vs. 8086 MASM 6.11\n");
    printf(" Timer: DOS BIOS Tick Counter (18.2065 ticks/sec) | Buffer: 4,096 bytes\n");
    printf("=============================================================================\n\n");

    /* -------------------------------------------------------------------
     * Parity Pre-Check (100% identical outputs required before timing)
     * ------------------------------------------------------------------- */
    res_c   = c_find_signature(g_buf_nomatch, CHUNK_SIZE, png_sig, 8U);
    res_asm = asm_find_signature(g_buf_nomatch, CHUNK_SIZE, png_sig, 8U);
    if (res_c != -1 || res_asm != -1) {
        printf("[FAIL] Parity A1 mismatch: C=%d ASM=%d\n", res_c, res_asm);
        return 1;
    }

    hits_c = 0U;
    pos = 0U;
    while (pos < CHUNK_SIZE) {
        res_c = c_find_signature(g_buf_multi + pos, (WORD)(CHUNK_SIZE - pos), jpg_sig, 3U);
        if (res_c < 0) break;
        hits_c++;
        pos = (WORD)(pos + (WORD)res_c + 1U);
    }

    hits_asm = 0U;
    pos = 0U;
    while (pos < CHUNK_SIZE) {
        res_asm = asm_find_signature(g_buf_multi + pos, (WORD)(CHUNK_SIZE - pos), jpg_sig, 3U);
        if (res_asm < 0) break;
        hits_asm++;
        pos = (WORD)(pos + (WORD)res_asm + 1U);
    }

    if (hits_c != 8U || hits_asm != 8U) {
        printf("[FAIL] Parity A2 mismatch: C=%u ASM=%u\n", hits_c, hits_asm);
        return 1;
    }

    crc_c   = c_crc16_update(CRC16_ARC_INIT, g_buf_crc, CHUNK_SIZE);
    crc_asm = asm_crc16_update(CRC16_ARC_INIT, g_buf_crc, CHUNK_SIZE);
    if (crc_c != crc_asm) {
        printf("[FAIL] Parity B mismatch: C=0x%04X ASM=0x%04X\n",
               (unsigned int)crc_c, (unsigned int)crc_asm);
        return 1;
    }

    printf("[PARITY OK] A1(No-Match)=-1 | A2(Multi-Match)=%u hits | B(CRC16)=0x%04X\n\n",
           (unsigned int)hits_asm, (unsigned int)crc_asm);

    /* -------------------------------------------------------------------
     * Benchmark A1: Signature Scan (Worst-Case No-Match)
     * ------------------------------------------------------------------- */
    bytes_a1 = (DWORD)SCAN_NOMATCH_ITER * (DWORD)CHUNK_SIZE;

    t_start = wait_next_tick();
    for (i = 0U; i < SCAN_NOMATCH_ITER; i++) {
        res_c = c_find_signature(g_buf_nomatch, CHUNK_SIZE, png_sig, 8U);
    }
    ticks_a1_c = biostime(0, 0L) - t_start;

    t_start = wait_next_tick();
    for (i = 0U; i < SCAN_NOMATCH_ITER; i++) {
        res_asm = asm_find_signature(g_buf_nomatch, CHUNK_SIZE, png_sig, 8U);
    }
    ticks_a1_asm = biostime(0, 0L) - t_start;

    /* -------------------------------------------------------------------
     * Benchmark A2: Signature Scan (Multi-Match, 8 JPEG hits/4KB)
     * ------------------------------------------------------------------- */
    bytes_a2 = (DWORD)SCAN_MULTI_ITER * (DWORD)CHUNK_SIZE;

    t_start = wait_next_tick();
    for (i = 0U; i < SCAN_MULTI_ITER; i++) {
        pos = 0U;
        while (pos < CHUNK_SIZE) {
            res_c = c_find_signature(g_buf_multi + pos, (WORD)(CHUNK_SIZE - pos), jpg_sig, 3U);
            if (res_c < 0) break;
            pos = (WORD)(pos + (WORD)res_c + 1U);
        }
    }
    ticks_a2_c = biostime(0, 0L) - t_start;

    t_start = wait_next_tick();
    for (i = 0U; i < SCAN_MULTI_ITER; i++) {
        pos = 0U;
        while (pos < CHUNK_SIZE) {
            res_asm = asm_find_signature(g_buf_multi + pos, (WORD)(CHUNK_SIZE - pos), jpg_sig, 3U);
            if (res_asm < 0) break;
            pos = (WORD)(pos + (WORD)res_asm + 1U);
        }
    }
    ticks_a2_asm = biostime(0, 0L) - t_start;

    /* -------------------------------------------------------------------
     * Benchmark B: CRC-16/ARC (0xA001) over 4,096-byte buffer
     * ------------------------------------------------------------------- */
    bytes_b = (DWORD)CRC_BENCH_ITER * (DWORD)CHUNK_SIZE;

    t_start = wait_next_tick();
    for (i = 0U; i < CRC_BENCH_ITER; i++) {
        crc_c = c_crc16_update(CRC16_ARC_INIT, g_buf_crc, CHUNK_SIZE);
    }
    ticks_b_c = biostime(0, 0L) - t_start;

    t_start = wait_next_tick();
    for (i = 0U; i < CRC_BENCH_ITER; i++) {
        crc_asm = asm_crc16_update(CRC16_ARC_INIT, g_buf_crc, CHUNK_SIZE);
    }
    ticks_b_asm = biostime(0, 0L) - t_start;

    /* Print Results Table */
    printf(" Benchmark                  Iters TotalBytes   Ticks     Secs       KB/s\n");
    printf(" -------------------------- ------ ---------- ------- -------- ----------\n");
    print_row("A1: Scan No-Match (C)",     SCAN_NOMATCH_ITER, bytes_a1, ticks_a1_c);
    print_row("A1: Scan No-Match (MASM)",  SCAN_NOMATCH_ITER, bytes_a1, ticks_a1_asm);
    print_row("A2: Scan Multi-Hit (C)",    SCAN_MULTI_ITER,   bytes_a2, ticks_a2_c);
    print_row("A2: Scan Multi-Hit (MASM)", SCAN_MULTI_ITER,   bytes_a2, ticks_a2_asm);
    print_row("B : CRC-16/ARC (C)",        CRC_BENCH_ITER,    bytes_b,  ticks_b_c);
    print_row("B : CRC-16/ARC (MASM)",     CRC_BENCH_ITER,    bytes_b,  ticks_b_asm);
    printf(" -------------------------------------------------------------------------\n");

    if (ticks_a1_asm > 0L) {
        printf(" Speedup A1 (Scan No-Match)  : %.2fx (C=%ld ticks vs MASM=%ld ticks)\n",
               (double)ticks_a1_c / (double)ticks_a1_asm, ticks_a1_c, ticks_a1_asm);
    }
    if (ticks_a2_asm > 0L) {
        printf(" Speedup A2 (Scan Multi-Hit) : %.2fx (C=%ld ticks vs MASM=%ld ticks)\n",
               (double)ticks_a2_c / (double)ticks_a2_asm, ticks_a2_c, ticks_a2_asm);
    }
    if (ticks_b_asm > 0L) {
        printf(" Speedup B  (CRC-16/ARC)     : %.2fx (C=%ld ticks vs MASM=%ld ticks)\n",
               (double)ticks_b_c / (double)ticks_b_asm, ticks_b_c, ticks_b_asm);
    }
    printf("STATUS: PASS\n");
    return 0;
}
