@echo off
REM =========================================================================
REM FORENSIX - 16-Bit Real-Mode DOS Build Script
REM Owner: Member 1 (Project Lead & Integration)
REM Verified Toolchain:
REM   C Compiler/Linker : Turbo C++ 3.0 (C:\TURBOC3\BIN\TCC.EXE, TLINK.EXE)
REM   Assembler         : Microsoft MASM 6.11 (E:\ML.EXE, 16-bit OMF)
REM   Memory Model      : SMALL (-ms / .MODEL SMALL), cdecl
REM Usage:
REM   BUILD.BAT         -- Full scratch build of BUILD\FORENSIX.EXE + .MAP
REM   BUILD.BAT clean   -- Remove compiled .OBJ, .EXE, and .MAP artifacts
REM   BUILD.BAT m1      -- Build and run Phase 4 Milestone 1 proof (M1TEST)
REM =========================================================================

if "%1"=="m1" goto build_m1
if "%1"=="M1" goto build_m1
if "%1"=="clean" goto do_clean
if "%1"=="CLEAN" goto do_clean

echo [FORENSIX] Starting full 16-bit SMALL model build...

echo [1/3] Assembling 8086 MASM 6.11 kernels...
ml /c /Cx /Zm /FoBUILD\SCANNER.OBJ ASM\SCANNER.ASM
if errorlevel 1 goto err_asm
ml /c /Cx /Zm /FoBUILD\CRC16.OBJ ASM\CRC16.ASM
if errorlevel 1 goto err_asm
ml /c /Cx /Zm /FoBUILD\BITOPS.OBJ ASM\BITOPS.ASM
if errorlevel 1 goto err_asm

echo [2/3] Compiling Turbo C 3.0 modules (-ms -w)...
tcc -c -ms -w -IINCLUDE -nBUILD SRC\MAIN.C
if errorlevel 1 goto err_cc
tcc -c -ms -w -IINCLUDE -nBUILD SRC\MENU.C
if errorlevel 1 goto err_cc
tcc -c -ms -w -IINCLUDE -nBUILD SRC\EVIDENCE.C
if errorlevel 1 goto err_cc
tcc -c -ms -w -IINCLUDE -nBUILD SRC\HEXVIEW.C
if errorlevel 1 goto err_cc
tcc -c -ms -w -IINCLUDE -nBUILD SRC\SIGSCAN.C
if errorlevel 1 goto err_cc
tcc -c -ms -w -IINCLUDE -nBUILD SRC\CARVING.C
if errorlevel 1 goto err_cc
tcc -c -ms -w -IINCLUDE -nBUILD SRC\CRCMGR.C
if errorlevel 1 goto err_cc
tcc -c -ms -w -IINCLUDE -nBUILD SRC\FAT16.C
if errorlevel 1 goto err_cc
tcc -c -ms -w -IINCLUDE -nBUILD SRC\REPORTER.C
if errorlevel 1 goto err_cc

echo [3/3] Linking BUILD\FORENSIX.EXE via @BUILD\LINK.RSP (16-bit OMF)...
tcc @BUILD\LINK.RSP
if errorlevel 1 goto err_link

echo [FORENSIX] BUILD SUCCEEDED: BUILD\FORENSIX.EXE
goto done

:build_m1
echo [FORENSIX] Phase 4 Milestone 1: C-to-MASM Integration Proof
cd M1TEST
ml /c /Cx /Zm add86.asm
if errorlevel 1 goto err_m1
tcc -c -ms test.c
if errorlevel 1 goto err_m1
tcc -ms -etest.exe test.obj add86.obj
if errorlevel 1 goto err_m1
echo [FORENSIX] Running TEST.EXE...
test.exe
cd ..
goto done

:do_clean
if exist BUILD\*.OBJ del BUILD\*.OBJ
if exist BUILD\*.EXE del BUILD\*.EXE
if exist BUILD\*.MAP del BUILD\*.MAP
if exist M1TEST\*.OBJ del M1TEST\*.OBJ
if exist M1TEST\*.EXE del M1TEST\*.EXE
echo [FORENSIX] Clean complete.
goto done

:err_asm
echo [ERROR] MASM 6.11 assembly failed!
goto done

:err_cc
echo [ERROR] Turbo C 3.0 compilation failed!
goto done

:err_link
echo [ERROR] TLINK linking failed!
goto done

:err_m1
cd ..
echo [ERROR] Milestone 1 build failed!
goto done

:done
