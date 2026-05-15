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
#define __NR_io_setup		243
#define __NR_io_destroy		244
#define __NR_io_getevents	245
#define __NR_io_submit		246
#define __NR_io_cancel		247

#define io_svc_clobber "1", "cc", "memory"

#define io_syscall1(type,fname,sname,type1,arg1)		\
type fname(type1 arg1) {					\
	register type1 __arg1 asm("2") = arg1;			\
	register long __svcres asm("2");			\
	long __res;						\
	__asm__ __volatile__ (					\
		"    .if %1 < 256\n"				\
		"    svc %b1\n"					\
		"    .else\n"					\
		"    la  %%r1,%1\n"				\
		"    .svc 0\n"					\
		"    .endif"					\
		: "=d" (__svcres)				\
		: "i" (__NR_##sname),				\
		  "0" (__arg1)					\
		: io_svc_clobber );				\
	__res = __svcres;					\
	return (type) __res;					\
}

#define io_syscall2(type,fname,sname,type1,arg1,type2,arg2)	\
type fname(type1 arg1, type2 arg2) {				\
	register type1 __arg1 asm("2") = arg1;			\
	register type2 __arg2 asm("3") = arg2;			\
	register long __svcres asm("2");			\
	long __res;						\
	__asm__ __volatile__ (					\
		"    .if %1 < 256\n"				\
		"    svc %b1\n"					\
		"    .else\n"					\
		"    la %%r1,%1\n"				\
		"    svc 0\n"					\
		"    .endif"					\
		: "=d" (__svcres)				\
		: "i" (__NR_##sname),				\
		  "0" (__arg1),					\
		  "d" (__arg2)					\
		: io_svc_clobber );				\
	__res = __svcres;					\
	return (type) __res;					\
}

#define io_syscall3(type,fname,sname,type1,arg1,type2,arg2,	\
		    type3,arg3)					\
type fname(type1 arg1, type2 arg2, type3 arg3) {		\
	register type1 __arg1 asm("2") = arg1;			\
	register type2 __arg2 asm("3") = arg2;			\
	register type3 __arg3 asm("4") = arg3;			\
	register long __svcres asm("2");			\
	long __res;						\
	__asm__ __volatile__ (					\
		"    .if %1 < 256\n"				\
		"    svc %b1\n"					\
		"    .else\n"					\
		"    la  %%r1,%1\n"				\
		"    svc 0\n"					\
		"    .endif"					\
		: "=d" (__svcres)				\
		: "i" (__NR_##sname),				\
		  "0" (__arg1),					\
		  "d" (__arg2),					\
		  "d" (__arg3)					\
		: io_svc_clobber );				\
	__res = __svcres;					\
	return (type) __res;					\
}

#define io_syscall4(type,fname,sname,type1,arg1,type2,arg2,	\
		    type3,arg3,type4,arg4)			\
type fname(type1 arg1, type2 arg2, type3 arg3, type4 arg4) {	\
	register type1 __arg1 asm("2") = arg1;			\
	register type2 __arg2 asm("3") = arg2;			\
	register type3 __arg3 asm("4") = arg3;			\
	register type4 __arg4 asm("5") = arg4;			\
	register long __svcres asm("2");			\
	long __res;						\
	__asm__ __volatile__ (					\
		"    .if %1 < 256\n"				\
		"    svc %b1\n"					\
		"    .else\n"					\
		"    la  %%r1,%1\n"				\
		"    svc 0\n"					\
		"    .endif"					\
		: "=d" (__svcres)				\
		: "i" (__NR_##sname),				\
		  "0" (__arg1),					\
		  "d" (__arg2),					\
		  "d" (__arg3),					\
		  "d" (__arg4)					\
		: io_svc_clobber );				\
	__res = __svcres;					\
	return (type) __res;					\
}

#define io_syscall5(type,fname,sname,type1,arg1,type2,arg2,	\
		    type3,arg3,type4,arg4,type5,arg5)		\
type fname(type1 arg1, type2 arg2, type3 arg3, type4 arg4,	\
	   type5 arg5) {					\
	register type1 __arg1 asm("2") = arg1;			\
	register type2 __arg2 asm("3") = arg2;			\
	register type3 __arg3 asm("4") = arg3;			\
	register type4 __arg4 asm("5") = arg4;			\
	register type5 __arg5 asm("6") = arg5;			\
	register long __svcres asm("2");			\
	long __res;						\
	__asm__ __volatile__ (					\
		"    .if %1 < 256\n"				\
		"    svc %b1\n"					\
		"    .else\n"					\
		"    la  %%r1,%1\n"				\
		"    svc 0\n"					\
		"    .endif"					\
		: "=d" (__svcres)				\
		: "i" (__NR_##sname),				\
		  "0" (__arg1),					\
		  "d" (__arg2),					\
		  "d" (__arg3),					\
		  "d" (__arg4),					\
		  "d" (__arg5)					\
		: io_svc_clobber );				\
	__res = __svcres;					\
	return (type) __res;					\
}
