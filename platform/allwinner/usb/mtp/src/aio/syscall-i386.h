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
#define __NR_io_setup		245
#define __NR_io_destroy		246
#define __NR_io_getevents	247
#define __NR_io_submit		248
#define __NR_io_cancel		249

#define io_syscall1(type,fname,sname,type1,arg1)	\
type fname(type1 arg1)					\
{							\
long __res;						\
__asm__ volatile ("xchgl %%edi,%%ebx\n"			\
		  "int $0x80\n"				\
		  "xchgl %%edi,%%ebx"			\
	: "=a" (__res)					\
	: "0" (__NR_##sname),"D" ((long)(arg1)));	\
return __res;						\
}

#define io_syscall2(type,fname,sname,type1,arg1,type2,arg2)		\
type fname(type1 arg1,type2 arg2)					\
{									\
long __res;								\
__asm__ volatile ("xchgl %%edi,%%ebx\n"					\
		  "int $0x80\n"						\
		  "xchgl %%edi,%%ebx"					\
	: "=a" (__res)							\
	: "0" (__NR_##sname),"D" ((long)(arg1)),"c" ((long)(arg2)));	\
return __res;								\
}

#define io_syscall3(type,fname,sname,type1,arg1,type2,arg2,type3,arg3)	\
type fname(type1 arg1,type2 arg2,type3 arg3)				\
{									\
long __res;								\
__asm__ volatile ("xchgl %%edi,%%ebx\n"					\
		  "int $0x80\n"						\
		  "xchgl %%edi,%%ebx"					\
	: "=a" (__res)							\
	: "0" (__NR_##sname),"D" ((long)(arg1)),"c" ((long)(arg2)),	\
		  "d" ((long)(arg3)));					\
return __res;								\
}

#define io_syscall4(type,fname,sname,type1,arg1,type2,arg2,type3,arg3,type4,arg4) \
type fname (type1 arg1, type2 arg2, type3 arg3, type4 arg4)		\
{									\
long __res;								\
__asm__ volatile ("xchgl %%edi,%%ebx\n"					\
		  "int $0x80\n"						\
		  "xchgl %%edi,%%ebx"					\
	: "=a" (__res)							\
	: "0" (__NR_##sname),"D" ((long)(arg1)),"c" ((long)(arg2)),	\
	  "d" ((long)(arg3)),"S" ((long)(arg4)));			\
return __res;								\
}

#define io_syscall5(type,fname,sname,type1,arg1,type2,arg2,type3,arg3,type4,arg4, \
	  type5,arg5)							\
type fname (type1 arg1,type2 arg2,type3 arg3,type4 arg4,type5 arg5)	\
{									\
long __res;								\
long tmp;								\
__asm__ volatile ("movl %%ebx,%7\n"					\
		  "movl %2,%%ebx\n"					\
		  "int $0x80\n"						\
		  "movl %7,%%ebx"					\
	: "=a" (__res)							\
	: "0" (__NR_##sname),"rm" ((long)(arg1)),"c" ((long)(arg2)),	\
	  "d" ((long)(arg3)),"S" ((long)(arg4)),"D" ((long)(arg5)), \
	  "m" (tmp));							\
return __res;								\
}
