/* =========================================================================
 * FORENSIX - Standalone Unit Test: Module 5 (Integrity Verification Engine)
 * File: SRC\TEST_CRC.C
 * Owner: Member 5 (Integrity Verification Engine)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * ========================================================================= */

#include <stdio.h>
#include <string.h>
#include "FORENSIC.H"
#include "ASMAPI.H"
#include "EVIDENCE.H"
#include "INTEGRTY.H"

/* Python-verified ground-truth CRC-16/ARC values */
#define EXPECTED_EVTEST_CRC  0xEBE1U
#define EXPECTED_EVMOD_CRC   0xC895U
#define EXPECTED_EMPTY_CRC   0x0000U
#define EXPECTED_RECBMP_CRC  0x400CU

int main(void)
{
    EvidenceCtx ctx;
    BYTE vec[9];
    WORD crc_c;
    WORD crc_asm;
    WORD crc_mod;
    WORD crc_emp;
    WORD crc_rec;
    WORD crc_chain;
    int  rc1;
    int  rc2;
    int  passed;
    int  failed;

    passed = 0;
    failed = 0;
    memset(&ctx, 0, sizeof(EvidenceCtx));
    memcpy(vec, "123456789", 9U);

    printf("=== FORENSIX Module 5 Unit Test: CRC16.ASM + CRCMGR.C ===\n\n");

    /* T1: Standard check vector "123456789" -> 0xBB3D in both C & MASM */
    crc_c   = c_crc16_update(CRC16_ARC_INIT, vec, 9U);
    crc_asm = asm_crc16_update(CRC16_ARC_INIT, vec, 9U);
    if (crc_c == CRC16_ARC_CHECK && crc_asm == CRC16_ARC_CHECK) {
        printf("[PASS] T1: Standard vector \"123456789\" -> C=0x%04X, MASM=0x%04X (exp 0xBB3D)\n",
               (unsigned int)crc_c, (unsigned int)crc_asm);
        passed++;
    } else {
        printf("[FAIL] T1: Standard vector C=0x%04X, MASM=0x%04X (exp 0xBB3D)\n",
               (unsigned int)crc_c, (unsigned int)crc_asm);
        failed++;
    }

    /* T2: Incremental multi-call chaining ("1234" then "56789") -> 0xBB3D */
    crc_chain = asm_crc16_update(CRC16_ARC_INIT, vec, 4U);
    crc_chain = asm_crc16_update(crc_chain, vec + 4, 5U);
    crc_c     = c_crc16_update(CRC16_ARC_INIT, vec, 4U);
    crc_c     = c_crc16_update(crc_c, vec + 4, 5U);
    if (crc_chain == CRC16_ARC_CHECK && crc_c == CRC16_ARC_CHECK) {
        printf("[PASS] T2: Incremental chaining (\"1234\"+\"56789\") -> C=0x%04X, MASM=0x%04X\n",
               (unsigned int)crc_c, (unsigned int)crc_chain);
        passed++;
    } else {
        printf("[FAIL] T2: Incremental chaining C=0x%04X, MASM=0x%04X\n",
               (unsigned int)crc_c, (unsigned int)crc_chain);
        failed++;
    }

    /* T3: Boundary checks (NULL buffer, len=0, EMPTY.BIN -> 0x0000) */
    crc_emp = 0xFFFFU;
    rc1 = ev_open(&ctx, "TESTDATA\\EMPTY.BIN");
    rc2 = crc16_evidence(&ctx, &crc_emp, 1);
    ev_close(&ctx);
    if (asm_crc16_update(0x1234U, NULL, 10U) == 0x1234U &&
        asm_crc16_update(0x1234U, vec, 0U) == 0x1234U &&
        c_crc16_update(0x1234U, NULL, 10U) == 0x1234U &&
        c_crc16_update(0x1234U, vec, 0U) == 0x1234U &&
        rc1 == FX_OK && rc2 == FX_OK && crc_emp == EXPECTED_EMPTY_CRC) {
        printf("[PASS] T3: NULL/len=0 guards preserve init_crc; EMPTY.BIN -> 0x%04X\n",
               (unsigned int)crc_emp);
        passed++;
    } else {
        printf("[FAIL] T3: Boundary check failed (rc1=%d rc2=%d emp=0x%04X)\n",
               rc1, rc2, (unsigned int)crc_emp);
        failed++;
    }

    /* T4: Full 4KB chunked CRC-16/ARC on TESTDATA\EVTEST.BIN (C vs MASM + ground truth) */
    rc1 = ev_open(&ctx, "TESTDATA\\EVTEST.BIN");
    crc_c   = 0U;
    crc_asm = 0U;
    if (rc1 == FX_OK &&
        crc16_evidence(&ctx, &crc_c, 0) == FX_OK &&
        crc16_evidence(&ctx, &crc_asm, 1) == FX_OK &&
        crc_c == EXPECTED_EVTEST_CRC &&
        crc_asm == EXPECTED_EVTEST_CRC) {
        printf("[PASS] T4: EVTEST.BIN 4KB chunked CRC -> C=0x%04X, MASM=0x%04X (matches ground truth)\n",
               (unsigned int)crc_c, (unsigned int)crc_asm);
        crc16_print_report("TESTDATA\\EVTEST.BIN", crc_asm, 1);
        passed++;
    } else {
        printf("[FAIL] T4: EVTEST.BIN C=0x%04X MASM=0x%04X (exp 0x%04X)\n",
               (unsigned int)crc_c, (unsigned int)crc_asm,
               (unsigned int)EXPECTED_EVTEST_CRC);
        failed++;
    }
    ev_close(&ctx);

    /* T5: Compare EVTEST.BIN vs 1-bit modified EVMOD.BIN -> MISMATCH */
    crc_mod = 0U;
    rc1 = crc16_file("TESTDATA\\EVMOD.BIN", &crc_mod, 1);
    if (rc1 == FX_OK &&
        crc_mod == EXPECTED_EVMOD_CRC &&
        crc16_compare(crc_asm, crc_mod) == 0 &&
        crc16_compare(crc_asm, crc_c) == 1) {
        printf("[PASS] T5: 1-bit flip in chunk 2 detected (EVMOD=0x%04X != EVTEST=0x%04X)\n",
               (unsigned int)crc_mod, (unsigned int)crc_asm);
        crc16_print_compare("TESTDATA\\EVTEST.BIN", crc_asm,
                            "TESTDATA\\EVMOD.BIN", crc_mod);
        passed++;
    } else {
        printf("[FAIL] T5: Comparison failed (rc1=%d mod=0x%04X exp=0x%04X)\n",
               rc1, (unsigned int)crc_mod, (unsigned int)EXPECTED_EVMOD_CRC);
        failed++;
    }

    /* T6: Recovered file CRC check on RECOVER\REC_0001.BMP */
    crc_rec = 0U;
    rc1 = crc16_file("RECOVER\\REC_0001.BMP", &crc_rec, 1);
    if (rc1 == FX_OK && crc_rec == EXPECTED_RECBMP_CRC) {
        printf("[PASS] T6: Recovered file RECOVER\\REC_0001.BMP -> 0x%04X (matches ground truth)\n",
               (unsigned int)crc_rec);
        passed++;
    } else {
        printf("[FAIL] T6: RECOVER\\REC_0001.BMP rc=%d crc=0x%04X (exp 0x%04X)\n",
               rc1, (unsigned int)crc_rec, (unsigned int)EXPECTED_RECBMP_CRC);
        failed++;
    }

    printf("\nSUMMARY: %d passed, %d failed\n", passed, failed);
    if (failed == 0) {
        printf("STATUS: PASS\n");
        return 0;
    }

    printf("STATUS: FAIL\n");
    return 1;
}
