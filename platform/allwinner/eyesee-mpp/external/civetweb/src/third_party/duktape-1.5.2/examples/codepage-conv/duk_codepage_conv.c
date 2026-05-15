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
/*
 *  Convert an 8-bit input string (e.g. ISO-8859-1) into CESU-8.
 *  Calling code supplies the "code page" as a 256-entry array of
 *  codepoints for the conversion.
 *
 *  This is useful when input data is in non-UTF-8 format and must
 *  be converted at runtime, e.g. when compiling non-UTF-8 source
 *  code.  Another alternative is to use e.g. iconv.
 */

#include "duktape.h"

/* Decode an 8-bit string using 'codepage' into Unicode codepoints and
 * re-encode into CESU-8.  Codepage argument must point to a 256-entry
 * table.  Only supports BMP (codepoints U+0000 to U+FFFF).
 */
void duk_decode_string_codepage(duk_context *ctx, const char *str, size_t len, unsigned int *codepage) {
	unsigned char *tmp;
	size_t tmplen, i;
	unsigned char *p;
	unsigned int cp;

	tmplen = 3 * len;  /* max expansion is 1 input byte -> 3 output bytes */
	if (tmplen / 3 != len) {
		/* Temporary buffer length wraps. */
		duk_error(ctx, DUK_ERR_RANGE_ERROR, "input string too long");
		return;
	}

	tmp = (unsigned char *) duk_push_fixed_buffer(ctx, tmplen);

	for (i = 0, p = tmp; i < len; i++) {
		cp = codepage[((unsigned char *) str)[i]] & 0xffffUL;
		if (cp < 0x80UL) {
			*p++ = (unsigned char) cp;
		} else if (cp < 0x800UL) {
			*p++ = (unsigned char) (0xc0 + ((cp >> 6) & 0x1f));
			*p++ = (unsigned char) (0x80 + (cp & 0x3f));
		} else {
			/* In CESU-8 all codepoints in [0x0000,0xFFFF] are
			 * allowed, including surrogates.
			 */
			*p++ = (unsigned char) (0xe0 + ((cp >> 12) & 0x0f));
			*p++ = (unsigned char) (0x80 + ((cp >> 6) & 0x3f));
			*p++ = (unsigned char) (0x80 + (cp & 0x3f));
		}
	}

	duk_push_lstring(ctx, (const char *) tmp, (duk_size_t) (p - tmp));

	/* [ ... tmp res ] */

	duk_remove(ctx, -2);
}
