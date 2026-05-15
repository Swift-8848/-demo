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
#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include "nosc.h"

#define NS_SAMPLE_RATE  (16000)
#define FRAME_SIZE      (1024)
#define CHANNUM         (1)
#define BUFLEN          (FRAME_SIZE*CHANNUM)

int main(int argc, char** argv)
{
	FILE* fin;
	FILE* fout;
	int items1;
	int count = 0;
	void* nosc;
	short bufferin[BUFLEN];
	ns_prms_t* prms = (ns_prms_t*)malloc(sizeof(ns_prms_t));

	fin = fopen("audio_data\\audio.pcm", "rb");
	
	fout = fopen("audio_data\\audio_out.pcm","wb");
	
	prms->sampling_rate = NS_SAMPLE_RATE;
	prms->max_suppression = -50;
	//prms->overlap_percent = OVERLAP_FIFTY;
	prms->overlap_percent = OVERLAP_SEVENTY_FIVE;

	prms->nonstat = HIGH_NONSTATIONAL;//MEDIUM_NONSTATIONAL;
	prms->channum = CHANNUM;

	nosc = NOSCinit(prms);

	items1 = fread(bufferin, sizeof(short), BUFLEN, fin);
	while(items1 > 0)
	{
		NOSCdec(nosc, bufferin, items1);
		fwrite(bufferin, sizeof(short), items1, fout);
		items1 = fread(bufferin,sizeof(short), BUFLEN, fin);
	}

	NOSCdestroy(nosc);

	free(prms);

	fclose(fin);
	fclose(fout);

	return 0;
}