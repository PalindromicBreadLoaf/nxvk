/*
 * Copyright © 2026 PalindromicBreadLoaf (palindromicbreadloaf@tuta.com)
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * dnro loader for nvk.
 */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <switch.h>

#include <dlink/dlink.h>

typedef void *(*gipa_fn)(void *instance, const char *name);

void nvk_dnro_provide_imports(void);

static void dnro_log(const char *fmt, ...) {
  va_list ap;
  FILE *f = fopen("sdmc:/nvk_dnro.log", "a");
  if (!f)
    return;
  va_start(ap, fmt);
  vfprintf(f, fmt, ap);
  va_end(ap);
  fputc('\n', f);
  fclose(f);
}

static void *g_mod;
static gipa_fn g_gipa;

void nvk_dnro_unload(void) {
  if (g_mod)
    dlink_close(g_mod);
  g_mod = NULL;
  g_gipa = NULL;
}

__attribute__((constructor(101))) static void nvk_dnro_register_unload(void) {
  atexit(nvk_dnro_unload);
}

int nvk_dnro_load(const char *dir) {
  if (g_gipa)
    return 0;

  if (dir)
    dlink_set_library_dir(dir);
  nvk_dnro_provide_imports();

  dnro_log("dlopen(nvk)");
  g_mod = dlopen("nvk", RTLD_LOCAL | RTLD_NOW);
  if (!g_mod) {
    const char *e = dlerror();
    fprintf(stderr, "nvk.dnro: load failed: %s\n", e ? e : "?");
    dnro_log("load failed: %s", e ? e : "?");
    return -1;
  }
  dnro_log("loaded");
  g_gipa = (gipa_fn)dlsym(g_mod, "vk_icdGetInstanceProcAddr");
  if (!g_gipa) {
    fprintf(stderr, "nvk.dnro: vk_icdGetInstanceProcAddr missing\n");
    dnro_log("vk_icdGetInstanceProcAddr missing");
    nvk_dnro_unload();
    return -1;
  }
  return 0;
}

void *vk_icdGetInstanceProcAddr(void *instance, const char *name) {
  if (nvk_dnro_load(NULL) != 0)
    return NULL;
  return g_gipa(instance, name);
}
