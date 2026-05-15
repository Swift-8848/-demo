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
#ifndef NOSC_H_
#define NOSC_H_

#ifdef __cplusplus
extern "C" {
#endif

/* overlap of window */
typedef enum
{
	OVERLAP_FIFTY,
	OVERLAP_SEVENTY_FIVE,
}overlap_t;

/* noise type for noise suppression */
typedef enum
{
	STATIONAL,
	LOW_NONSTATIONAL,
	MEDIUM_NONSTATIONAL,
	HIGH_NONSTATIONAL

}sta_t;

/* noise suppression parameters */
typedef struct
{
	/* sampling rate */
	int sampling_rate;
	/*channel num*/
	int channum;
	/* maximum amount of suppression allowed for noise reduction */
	int max_suppression;
	/* overlap of window */
	overlap_t overlap_percent;
	/* stationarity of noise */
	sta_t nonstat;
}ns_prms_t;

/*
	description:
		create and initialise NOSC controller handle
	input:
		prms: parameters
	return value:
		NOSC controller handle
*/
void* NOSCinit(ns_prms_t* prms);
/*
	description
		decreate NOSC controller handle
	input:
		handle: the handle
	return value:
		none
*/
void NOSCdestroy(void* handle);
/*
	description:
		process one frame
	prms:
		   handle: then NOSC handle
		     xout: the signal to process
		framesize: frame size(framesize = byteslen/2)
	return value:
		none
*/
void NOSCdec(void* handle, short* xout, int framesize);


#ifdef __cplusplus
}
#endif

#endif//NOSC_H_