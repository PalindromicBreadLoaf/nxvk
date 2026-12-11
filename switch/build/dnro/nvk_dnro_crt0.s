/*
 * Copyright © 2026 PalindromicBreadLoaf (palindromicbreadloaf@tuta.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * NRO entry word and MOD0 header.
 */
.section .crt0, "ax"
.global _start
.type _start, %function
_start:
   b _start
   .word __nx_mod0 - _start
   .space 8, 0
   .org 0xf0

.global __nx_mod0
.type __nx_mod0, %object
__nx_mod0:
   .ascii "MOD0"
   .word _DYNAMIC - __nx_mod0
   .word 0 /* bss start */
   .word 0 /* bss end */
   .word 0 /* eh_frame_hdr start */
   .word 0 /* eh_frame_hdr end */
   .word 0 /* runtime module object */
.size __nx_mod0, . - __nx_mod0
