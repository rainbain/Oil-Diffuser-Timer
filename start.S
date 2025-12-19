/**
 * @file start.s
 * @brief Oil Diffuser start.s
 *
 * Early init.
 *
 * @author Samuel Fitzsimons (rainbain)
 * @date 2025
 * @license GPLv2 (see LICENSE file)
 */

    .section .text
    .global _start

    .extern main
    .extern memset
    .extern memcpy

    .extern _sidata
    .extern _sdata
    .extern _data_size
    .extern _sbss
    .extern _bss_size
    .extern _estack

_start:
    // Stack pointer, and global pointer
    la sp, _estack
    la gp, __global_pointer$

    // Copy .data to RAM
    la a0, _sdata
    la a1, _sidata
    la a2, _data_size
    call memcpy

    // Zero out .bss section
    la a0, _sbss
    mv a1, x0
    la a2, _bss_size
    call memset

    // run main program
    call main

    // We should never return
trap:
    j trap