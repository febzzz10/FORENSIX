/* =========================================================================
 * FORENSIX - Hybrid C & 8086 Assembly Digital Forensics Engine
 * File: SRC\MAIN.C
 * Owner: Member 1 (Project Lead & Integration)
 * Compiler: Turbo C 3.0 (ANSI C89, SMALL memory model -ms)
 * Purpose: Application entry point allocating static ForensixSession in
 *          DGROUP (avoiding 16-bit DOS stack overflow) and launching menu.
 * ========================================================================= */

#include "MENU.H"

/* Static master session state in DGROUP (never placed on 4KB DOS stack) */
static ForensixSession g_session;

int main(void)
{
    menu_session_init(&g_session);
    menu_run_loop(&g_session);
    return 0;
}
