/*
 * Copyright 2022 Yonggang Luo
 * SPDX-License-Identifier: MIT
 */

#include "u_call_once.h"
#include "detect_os.h"

struct util_call_once_context_t
{
   const void *data;
   util_call_once_data_func func;
};

#if DETECT_OS_HORIZON
static tss_t call_once_key;
static once_flag call_once_key_flag = ONCE_FLAG_INIT;

static void
call_once_key_create(void)
{
   tss_create(&call_once_key, NULL);
}

static void
util_call_once_data_slow_once(void)
{
   struct util_call_once_context_t *once_context = tss_get(call_once_key);
   once_context->func(once_context->data);
}

void
util_call_once_data_slow(once_flag *once, util_call_once_data_func func, const void *data)
{
   struct util_call_once_context_t once_context = { data, func };
   call_once(&call_once_key_flag, call_once_key_create);
   tss_set(call_once_key, &once_context);
   call_once(once, util_call_once_data_slow_once);
}
#else
static thread_local struct util_call_once_context_t call_once_context;

static void
util_call_once_data_slow_once(void)
{
   struct util_call_once_context_t *once_context = &call_once_context;
   once_context->func(once_context->data);
}

void
util_call_once_data_slow(once_flag *once, util_call_once_data_func func, const void *data)
{
   struct util_call_once_context_t *once_context = &call_once_context;
   once_context->data = data;
   once_context->func = func;
   call_once(once, util_call_once_data_slow_once);
}
#endif
