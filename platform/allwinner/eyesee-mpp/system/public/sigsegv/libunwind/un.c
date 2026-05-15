/*
* Copyright (c) 2019-2025 Allwinner Technology Co., Ltd. ALL rights reserved.
*
* Allwinner is a trademark of Allwinner Technology Co.,Ltd., registered in
* the the people's Republic of China and other countries.
* All Allwinner Technology Co.,Ltd. trademarks are used with permission.
*
* DISCLAIMER
* THIRD PARTY LICENCES MAY BE REQUIRED TO IMPLEMENT THE SOLUTION/PRODUCT.
* IF YOU NEED TO INTEGRATE THIRD PARTY’S TECHNOLOGY (SONY, DTS, DOLBY, AVS OR MPEGLA, ETC.)
* IN ALLWINNERS’SDK OR PRODUCTS, YOU SHALL BE SOLELY RESPONSIBLE TO OBTAIN
* ALL APPROPRIATELY REQUIRED THIRD PARTY LICENCES.
* ALLWINNER SHALL HAVE NO WARRANTY, INDEMNITY OR OTHER OBLIGATIONS WITH RESPECT TO MATTERS
* COVERED UNDER ANY REQUIRED THIRD PARTY LICENSE.
* YOU ARE SOLELY RESPONSIBLE FOR YOUR USAGE OF THIRD PARTY’S TECHNOLOGY.
*
*
* THIS SOFTWARE IS PROVIDED BY ALLWINNER"AS IS" AND TO THE MAXIMUM EXTENT
* PERMITTED BY LAW, ALLWINNER EXPRESSLY DISCLAIMS ALL WARRANTIES OF ANY KIND,
* WHETHER EXPRESS, IMPLIED OR STATUTORY, INCLUDING WITHOUT LIMITATION REGARDING
* THE TITLE, NON-INFRINGEMENT, ACCURACY, CONDITION, COMPLETENESS, PERFORMANCE
* OR MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE.
* IN NO EVENT SHALL ALLWINNER BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
* SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
* NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
* LOSS OF USE, DATA, OR PROFITS, OR BUSINESS INTERRUPTION)
* HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT,
* STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
* ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
* OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#ifndef _GNU_SOURCE
	#define _GNU_SOURCE         /* See feature_test_macros(7) */
#endif
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#define UNW_LOCAL_ONLY
#include <libunwind.h>

void show_backtrace (void)
{
#if 1
	unw_context_t uc;
	unw_cursor_t cursor;
	unw_word_t ip, sp;

	int i = 0;

	unw_getcontext(&uc);
	unw_init_local(&cursor, &uc);
	while (unw_step(&cursor) > 0) {
		unw_get_reg(&cursor, UNW_REG_IP, &ip);
		unw_get_reg(&cursor, UNW_REG_SP, &sp);
		if (ip == (unw_word_t)0) break;

#if 0
//		printf ("ip = %lx, sp = %lx\n", (long)ip, (long)sp);
		char bufp[64];
		unw_word_t offp;
		if (unw_get_proc_name(&cursor, bufp, 64, &offp) == 0) {
			fprintf(stderr, "%02d: %p <%s + %lu>\n", ++i, (void *)ip, bufp, (unsigned long)offp);
		}
		if (strcmp(bufp, "__libc_start_main") == 0) {
			break;
		}
#else
		Dl_info dl_info = { 0 };
		if (!dladdr((void *)ip, &dl_info))	break;
        const char *sname = dl_info.dli_sname;
        fprintf(stderr, "%2d: %p <%s + %lu> (%s)\n", ++i, (void *)ip, sname,
                (unsigned long)ip - (unsigned long)dl_info.dli_saddr, dl_info.dli_fname);
        if (dl_info.dli_sname && !strcmp(dl_info.dli_sname, "__libc_start_main")) {
        	break;
        }
#endif
	}
#else
	void *bufp[16];
	void **pbufp = bufp;
	int depth, ii, i = 0;
	depth = unw_backtrace(pbufp, 16);
	for (ii = 0; ii < depth; ++ii) {
		Dl_info dl_info = { 0 };
		if (!dladdr(bufp[ii], &dl_info))	break;
        const char *sname = dl_info.dli_sname;
        fprintf(stderr, "%2d: %p <%s + %lu> (%s)\n", ++i, bufp[ii], sname,
                (unsigned long)bufp[ii] - (unsigned long)dl_info.dli_saddr, dl_info.dli_fname);
        if (dl_info.dli_sname && !strcmp(dl_info.dli_sname, "__libc_start_main")) {
        	break;
        }
	}
#endif
}

static void sigsegv_handler(int signo, siginfo_t *info, void *ptr)
{
	show_backtrace();
	_exit(0);
}

void func2(void)
{
	char *p = (char *)0x12345678;
	*p = '\0';
}

void func1(void)
{
	func2();
}

void func0(void)
{
	func1();
}

/* Set a signal handler. */
#define SETSIG(sa, sig, fun, flags)     \
        do {                            \
            sa.sa_sigaction = fun;      \
            sa.sa_flags = flags;        \
            sigemptyset(&sa.sa_mask);   \
            sigaction(sig, &sa, NULL);  \
        } while(0)

int main(int ac, const char *av[])
{
    struct sigaction sa;
    SETSIG(sa, SIGSEGV, sigsegv_handler, SA_SIGINFO);

	func0();
	exit(EXIT_SUCCESS);
}
