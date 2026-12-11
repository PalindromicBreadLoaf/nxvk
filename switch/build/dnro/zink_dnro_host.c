/*
 * Copyright © 2026 PalindromicBreadLoaf (palindromicbreadloaf@tuta.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * dnro loader for zink.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <switch.h>

#include <dlink/dlink.h>

void zink_dnro_provide_imports(void);

extern void *zink_dnro_slots[];
extern const char *const zink_dnro_names[];
extern const unsigned zink_dnro_count;

static void *g_mod;

static void
dnro_log(const char *fmt, ...)
{
   va_list ap;
   FILE *f = fopen("sdmc:/zink_dnro.log", "a");
   if (!f)
      return;
   va_start(ap, fmt);
   vfprintf(f, fmt, ap);
   va_end(ap);
   fputc('\n', f);
   fclose(f);
}

void
zink_dnro_unload(void)
{
   if (g_mod)
      dlink_close(g_mod);
   g_mod = NULL;
}

int
zink_dnro_load(const char *dir)
{
   if (g_mod)
      return 0;

   if (dir)
      dlink_set_library_dir(dir);
   zink_dnro_provide_imports();

   dnro_log("dlopen(zink)");
   g_mod = dlopen("zink", RTLD_LOCAL | RTLD_NOW);
   if (!g_mod) {
      const char *e = dlerror();
      fprintf(stderr, "zink.dnro: load failed: %s\n", e ? e : "?");
      dnro_log("load failed: %s", e ? e : "?");
      return -1;
   }
   for (unsigned i = 0; i < zink_dnro_count; i++) {
      zink_dnro_slots[i] = dlsym(g_mod, zink_dnro_names[i]);
      if (!zink_dnro_slots[i])
         dnro_log("missing %s", zink_dnro_names[i]);
   }
   dnro_log("loaded");
   atexit(zink_dnro_unload);
   return 0;
}

void
zink_dnro_load_or_die(void)
{
   if (zink_dnro_load(NULL) != 0)
      abort();
}

__asm__(
   ".text\n"
   ".global zink_dnro_tramp\n"
   ".type zink_dnro_tramp, %function\n"
   "zink_dnro_tramp:\n"
   "   adrp x16, zink_dnro_slots\n"
   "   add  x16, x16, :lo12:zink_dnro_slots\n"
   "   ldr  x16, [x16, x17, lsl #3]\n"
   "   cbz  x16, 1f\n"
   "   br   x16\n"
   "1: stp  x29, x30, [sp, #-224]!\n"
   "   mov  x29, sp\n"
   "   stp  x0, x1, [sp, #16]\n"
   "   stp  x2, x3, [sp, #32]\n"
   "   stp  x4, x5, [sp, #48]\n"
   "   stp  x6, x7, [sp, #64]\n"
   "   stp  x8, x17, [sp, #80]\n"
   "   stp  q0, q1, [sp, #96]\n"
   "   stp  q2, q3, [sp, #128]\n"
   "   stp  q4, q5, [sp, #160]\n"
   "   stp  q6, q7, [sp, #192]\n"
   "   bl   zink_dnro_load_or_die\n"
   "   ldp  q6, q7, [sp, #192]\n"
   "   ldp  q4, q5, [sp, #160]\n"
   "   ldp  q2, q3, [sp, #128]\n"
   "   ldp  q0, q1, [sp, #96]\n"
   "   ldp  x8, x17, [sp, #80]\n"
   "   ldp  x6, x7, [sp, #64]\n"
   "   ldp  x4, x5, [sp, #48]\n"
   "   ldp  x2, x3, [sp, #32]\n"
   "   ldp  x0, x1, [sp, #16]\n"
   "   ldp  x29, x30, [sp], #224\n"
   "   b    zink_dnro_tramp\n"
   ".size zink_dnro_tramp, . - zink_dnro_tramp\n");
