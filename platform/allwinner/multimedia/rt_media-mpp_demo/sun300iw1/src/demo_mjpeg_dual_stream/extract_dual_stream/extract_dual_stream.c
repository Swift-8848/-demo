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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

struct dual_stream_info
{
    int off0;
    int off1;
    int off2;
    int len0;
    int len1;
    int len2;
};

int extract_dual_stram(uint8_t *jpeg_data, int jpeg_data_len, struct dual_stream_info *dual_stream)
{
	uint8_t *data = jpeg_data;
	int offset = 0;
	uint16_t marker_id = 0;

	while (1)
	{
		if (offset >= jpeg_data_len)
			break;

		marker_id = data[offset] << 8 | data[offset + 1];
		//printf("0x%x %d\n", marker_id, offset);
		//if (marker_id == 0xFFD8)
		//printf("SOI\n");
		if (marker_id == 0xFFE0)
		{
			//printf("APP0\n");
			offset += 2;
			int16_t app0_len = data[offset] << 8 | data[offset + 1];
			offset += app0_len;
			continue;
		}
		if (marker_id == 0xFFE7)
		{
			//printf("APP7\n");
			offset += 2;
			uint16_t app7_len = data[offset] << 8 | data[offset + 1];
			//printf("app7 len 0x%x\n", app7_len);
			offset += 2;
			uint8_t video_info = data[offset];
			//printf("video0 info 0x%x\n", video_info);
			offset += 1;
			uint8_t video_fps = data[offset];
			//printf("video0 fps 0x%x\n", video_fps);
			offset += 7;
			uint16_t video_len = data[offset] << 8 | data[offset + 1];
			//printf("video0 len 0x%x\n", video_len);
			offset += 2;
			dual_stream->off0 = offset;
			dual_stream->len0 = video_len - 2;
			offset += dual_stream->len0;
			continue;
		}
		/*if (marker_id == 0xFFE8)
		{
			//printf("APP8\n");
			offset += 2;
			uint16_t app7_len = data[offset] << 8 | data[offset + 1];
			//printf("app7 len 0x%x\n", app7_len);
			offset += 2;
			uint8_t video_info = data[offset];
			//printf("video1 info 0x%x\n", video_info);
			offset += 1;
			uint8_t video_fps = data[offset];
			//printf("video1 fps 0x%x\n", video_fps);
			offset += 7;
			uint16_t video_len = data[offset] << 8 | data[offset + 1];
			//printf("video1 len 0x%x\n", video_len);
			offset += 2;
			dual_stream->off1 = offset;
			dual_stream->len1 = video_len - 2;
			offset += dual_stream->len0;
			continue;
		}
		if (marker_id == 0xFFE9)
		{
			//printf("APP8\n");
			offset += 2;
			uint16_t app7_len = data[offset] << 8 | data[offset + 1];
			//printf("app7 len 0x%x\n", app7_len);
			offset += 2;
			uint8_t video_info = data[offset];
			//printf("video2 info 0x%x\n", video_info);
			offset += 1;
			uint8_t video_fps = data[offset];
			//printf("video2 fps 0x%x\n", video_fps);
			offset += 7;
			uint16_t video_len = data[offset] << 8 | data[offset + 1];
			//printf("video2 len 0x%x\n", video_len);
			offset += 2;
			dual_stream->off2 = offset;
			dual_stream->len2 = video_len - 2;
			offset += dual_stream->len2;
			continue;
		}*/
		if (marker_id == 0xFFDB)
		{
			//printf("DQT\n");
			break;
		}
		offset++;
	}
	return 0;
}

int main(int argc, char *argv[])
{
	if (argc < 2) {
		printf("example: ./cut_jpg test.raw\n");
		return -1;
	}

	FILE *fp = fopen(argv[1], "rb");
	if (!fp) {
		printf("open %s fail!\n", argv[1]);
		return -1;
	}
	fseek(fp, 0, SEEK_END);
	int len = ftell(fp);
	uint8_t *buf = malloc(len);
	if (!buf)
		printf("malloc %d len fail!\n", len);
	memset(buf, 0, len);
	fseek(fp, 0, SEEK_SET);
	fread(buf, len, 1, fp);

	FILE *fp_dual_stream = fopen("dual_stream.raw", "wb");
	if (!fp_dual_stream)
		printf("dual_stream.raw open fail!\n");

	unsigned long long offset = 0, soi_off = 0, eoi_off = 0;
	uint16_t eoi, soi, mark;
	int jpg_cnt = 0;
	while (1) {
		if (offset >= (len - 1))
			break;

		mark = buf[offset] << 8 | buf[offset+1];
		if (mark == 0xFFD8) {
			soi_off = offset;
			//printf("mark %x  soi offset %llu eoi offset %llu\n", mark, soi_off, eoi_off);
		}
		if (mark == 0xFFD9) {
			eoi_off = offset;
			//printf("mark %x  soi offset %llu eoi offset %llu\n", mark, soi_off, eoi_off);
		}
		if (eoi_off > soi_off) {
			//printf("soi offset %llu eoi offset %llu\n", soi_off, eoi_off);

			char file[128] = {0};
			sprintf(file, "./jpg/%04d.jpg", jpg_cnt);
			FILE *jpg = fopen(file, "wb");
			if (jpg) {
				fwrite(buf+soi_off, eoi_off-soi_off+2, 1, jpg);
				fclose(jpg);
				jpg_cnt++;
			} else
				printf("open %s fail!\n", file);

			struct dual_stream_info stream_info;
			memset(&stream_info, 0, sizeof(stream_info));
			extract_dual_stram(buf+soi_off, eoi_off-soi_off+2, &stream_info);
			if (fp_dual_stream) {
			if (stream_info.off0 && stream_info.off0)
				fwrite(buf+soi_off+stream_info.off0, stream_info.len0, 1, fp_dual_stream);
			if (stream_info.off1 && stream_info.len1)
				fwrite(buf+soi_off+stream_info.off1, stream_info.len1, 1, fp_dual_stream);
			if (stream_info.off2 && stream_info.len2)
				fwrite(buf+soi_off+stream_info.off2, stream_info.len2, 1, fp_dual_stream);
			}

			eoi_off = 0;
			soi_off = 0;
		}
		offset++;
	}

    if (fp_dual_stream)
        fclose(fp_dual_stream);
	free(buf);
	fclose(fp);
}
