/*
 * Copyright (C) 2017 XRADIO TECHNOLOGY CO., LTD. All rights reserved.
 *
 *  Redistribution and use in source and binary forms, with or without
 *  modification, are permitted provided that the following conditions
 *  are met:
 *    1. Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *    2. Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the
 *       distribution.
 *    3. Neither the name of XRADIO TECHNOLOGY CO., LTD. nor the names of
 *       its contributors may be used to endorse or promote products derived
 *       from this software without specific prior written permission.
 *
 *  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 *  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 *  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 *  A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 *  OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 *  SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 *  LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 *  DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 *  THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 *  (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 *  OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <errno.h>

#define CONFIG_MALLOC_TRACE 1

#ifdef CONFIG_MALLOC_TRACE
#include "heap_trace.h"
#endif

void *__real_malloc(size_t size);
void *__real_realloc(void *ptr, size_t size);
void __real_free(void *ptr);

#if defined(CONFIG_MALLOC_TRACE)
static uint8_t g_do_reallocing = 0; /* flag for realloc() */
#endif

void *__wrap_malloc(size_t size)
{
    void *ptr;
    size_t real_size = size;

    malloc_mutex_lock();

    //printf("malloc... size: %d\n", size);
#ifdef CONFIG_MALLOC_TRACE
    if (!g_do_reallocing) {
        real_size += HEAP_MAGIC_LEN;
    }
#endif

    ptr = __real_malloc(real_size);
#ifdef CONFIG_MALLOC_TRACE
    if (!g_do_reallocing) {
        heap_trace_malloc(ptr, real_size - HEAP_MAGIC_LEN);
    }
#endif

    malloc_mutex_unlock();
    return ptr;
}

void *__wrap_realloc(void *ptr, size_t size)
{
    //printf("realloc... size: %p,%d\n", ptr, size);
    void *new_ptr = NULL;
    size_t real_size = size;
    malloc_mutex_lock();

#if defined(CONFIG_MALLOC_TRACE)
    g_do_reallocing = 1;
#endif
#ifdef CONFIG_MALLOC_TRACE
    if (size != 0) {
        real_size += HEAP_MAGIC_LEN;
    }
#endif
    new_ptr = __real_realloc(ptr, real_size);
#ifdef CONFIG_MALLOC_TRACE
    if (size == 0) {
        heap_trace_realloc(ptr, new_ptr, size);
    } else {
        heap_trace_realloc(ptr, new_ptr, real_size - HEAP_MAGIC_LEN);
    }
#endif

#if defined(CONFIG_MALLOC_TRACE)
    g_do_reallocing = 0;
#endif

    malloc_mutex_unlock();

    return new_ptr;
}

void __wrap_free(void *ptr)
{
    if (ptr == NULL) {
        return;
    }
    //printf("free... size: %p\n", ptr);
    malloc_mutex_lock();
#ifdef CONFIG_MALLOC_TRACE
    if (!g_do_reallocing) {
        heap_trace_free(ptr);
    }
#endif
    __real_free(ptr);
    malloc_mutex_unlock();
}

/**
  Any undefined reference to symbol will be resolved to "__wrap_symbol" by linker, so "malloc()" here will be resolved
  to "__wrap_malloc()".

  Don't use __real_calloc(), because destination is to detect memory leak and buffer flow, we need record information
  in heap list, so for simple, we reuse __wrap_malloc(). If we use __real_calloc(), we need record information here,
  it is foolish. And if app link to libc.a and libc.a use malloc() to implement calloc(), it will call __wrap_malloc()
  and record again, it will lead to record same memory twice, and lead to disaster.
*/
void *__wrap_calloc(size_t nmemb, size_t size)
{
    //printf("calloc... size: %d-%d\n", nmemb, size);
    void *ptr;
    size *= nmemb;
    ptr = malloc(size);
    if (ptr)
    {
        memset(ptr, 0, size);
    }
    return ptr;
}

/**
  Don't use __real_reallocarray(), the reason is same to __wrap_calloc().
*/
void *__wrap_reallocarray(void *ptr, size_t nmemb, size_t size)
{
    //printf("reallocarray... size: %p,%d-%d\n", ptr, nmemb, size);
    if (size > 0 && nmemb > SIZE_MAX / size)
    {
        printf("fatal error! reallocarray... size: %p,%d-%d fail\n", ptr, nmemb, size);
        errno = ENOMEM;
        return NULL;
    }
    return realloc(ptr, size*nmemb);
}

