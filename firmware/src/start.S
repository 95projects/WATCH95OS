# SPDX-License-Identifier: MPL-2.0
# Copyright (c) 2026 Quadrat

    .section .text.start
    .globl _start
_start:
    la   sp, _stack_top

    # .bss auf 0 setzen
    la   a0, _bss_start
    la   a1, _bss_end
1:  bgeu a0, a1, 2f
    sw   zero, 0(a0)
    addi a0, a0, 4
    j    1b
2:
    call main

    # main() soll nie zurückkehren. Falls doch: hier anhalten.
3:  j    3b
