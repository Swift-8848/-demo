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
#ifndef	__RAWMUXER_H
#define	__RAWMUXER_H

#include <encoder_type.h>
#include <record_writer.h>
#include <cedarx_stream.h>

#define offset_t int
#define RAW_SYNC_HEADER 0x00005A00
#define RAW_BYTEIO_BUFFER_SIZE 256
#define RAW_MAX_STREAM_COUNT 8
#define MKTAG(a,b,c,d) (a | (b << 8) | (c << 16) | (d << 24))


typedef struct RAWCODECINFO {
	enum CodecType  codec_type;
	enum CodecID	codec_id;			/* see CODEC_TYPE_xxx */

    int			bit_rate;
	int			width, height;
	int         frame_rate;

    int			sample_rate;		// samples per second
    int			channels;
    unsigned int			bits_per_sample;

	unsigned int			frame_size;
	unsigned int	        byte_per_frame;

	unsigned char*         extradata;
	unsigned int         extradata_size;
} RAWCODECINFO;

typedef struct RAWTRACKHEADER{
	int  Length;
	char Version;
	char Flags;
	char StreamType[4];
}RAWTRACKHEADER;

typedef struct RAWTRACK {
	int PacketLength;
	unsigned char  StreamIndex;
	unsigned int Duration;
	unsigned char  PacketFlags;

	int64_t TimeStamp;
	unsigned char  Identifier[4];
	unsigned int CRC;

	unsigned char  *PacketData;
	RAWCODECINFO CodecInfo;
	RAWTRACKHEADER TrackHeader;
} RAWTRACK;

typedef struct RAWCONTEXT {
	RawPacketHeader RawPacketHdr;
	unsigned char PacketNumInStream;
	unsigned short SequenceNumInPacket;
	int TrackCount;
	//int VideoStreamIndex;
	int AudioStreamIndex;
	RAWTRACK *Track[RAW_MAX_STREAM_COUNT];

	struct cdx_stream_info *OutStreamHandle;
	CedarXDataSourceDesc datasource_desc;
} RAWCONTEXT;

#endif

