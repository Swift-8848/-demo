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
#define __NR_io_setup		1238
#define __NR_io_destroy		1239
#define __NR_io_getevents	1240
#define __NR_io_submit		1241
#define __NR_io_cancel		1242

#define __ia64_raw_syscall(fname, sname) \
	__asm__ (".text\n"						\
		".globl " SYMSTR(fname) "\n"				\
		".proc " SYMSTR(fname) "\n"				\
		SYMSTR(fname) ":\n"					\
		"	mov r15=" SYMSTR( __NR_ ## sname ) "\n"		\
		"	break 0x100000\n"				\
		"	;;\n"						\
		"	cmp.eq p6,p0=-1,r10\n"				\
		"	;;\n"						\
		"	(p6) sub r8=0,r8\n"				\
		"	br.ret.sptk.few b0\n"				\
		".size " SYMSTR(fname) ", . - " SYMSTR(fname) "\n"	\
		".endp " SYMSTR(fname) "\n"				\
	);

#define io_syscall0(type, name)						\
	extern type name(void);						\
	__ia64_raw_syscall(name);

#define io_syscall1(type, fname, sname, type1, arg1)			\
	extern type fname(type1 arg1);					\
	__ia64_raw_syscall(fname, sname);

#define io_syscall2(type, fname, sname, type1, arg1, type2, arg2)	\
	extern type fname(type1 arg1, type2 arg2);			\
	__ia64_raw_syscall(fname, sname);

#define io_syscall3(type, fname, sname, type1, arg1, type2, arg2, type3, arg3)	\
	extern type fname(type1 arg1, type2 arg2, type3 arg3);		\
	__ia64_raw_syscall(fname, sname);

#define io_syscall4(type, fname, sname, type1, arg1, type2, arg2, type3, arg3, type4, arg4)	\
	extern type fname(type1 arg1, type2 arg2, type3 arg3, type4 arg4);		\
	__ia64_raw_syscall(fname, sname);

#define io_syscall5(type, fname, sname, type1, arg1, type2, arg2, type3, arg3, type4, arg4, type5, arg5)	\
	extern type fname(type1 arg1, type2 arg2, type3 arg3, type4 arg4, type5 arg5);			\
	__ia64_raw_syscall(fname, sname);
