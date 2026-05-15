/*
 * Copyright (C) 2022  Allwinnertech
 * Author: zhangxuswc <zhangxuswc@allwinnertech.com>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "debug.h"
#include "fcm/fcm.h"
#include "hardwares/driver_api.h"
#include "pqal.h"
#include "pqdata/config.h"
#include "sockets/protocol.h"

#define CTC_REG_COUNT			7
#define DLC_REG_COUNT			 11
#define FTD_REG_COUNT			 11
#define DLC_USER_DEBUG_PARAM_CNT (0x15) // 21
#define DLC_CURVE_CTRL_POINT_MAX (0x20) // 32

typedef struct _ftd_module_param_t {
	int id; // 29
	unsigned int value[FTD_REG_COUNT];
} ftd_module_param_t;

typedef struct _ctc_param_t
{
	int id; //30
	/*
	* CTC_EN,
	* R_GAIN,
	* G_GAIN,
	* B_GAIN,
	* R_OFFSET,
	* G_OFFSET,
	* B_OFFSET
	 */
	int value[CTC_REG_COUNT];
}ctc_param_t;

static int get_dispdev_fd(void)
{
	static int devfd = -1;
	if (devfd < 0) {
		devfd = open("/dev/disp", O_RDWR);
	}
	return devfd;
}

// ------------------------------------------------------------------------------------------//
//                                         LTI                                               //
// ------------------------------------------------------------------------------------------//
#define LTI_OFFSET	0x06800 /* LTI offset based on RTMX */
#define LTI_REG_NUM 12

struct lti_sharp {
	int id;
	char enable;
	char cstm_coeff0;
	char cstm_coeff1;
	char cstm_coeff2;
	char cstm_coeff3;
	char cstm_coeff4;
	char fir_gain;
	short cor_th;
	char diff_slope;
	char diff_offset;
	char edge_gain;
	char sel;
	char win_expansion;
	char nolinear_limmit_en;
	char peak_limmit;
	char core_x;
	char clip_y;
	char edge_level_th;
} __attribute__((packed));

static void get_lti_register_offset(struct register_data *data)
{
	data[0].offset = LTI_OFFSET;		 /* bit 0: enable, bit 8: sel, bit 16: nolinear_limmit_en */
	data[1].offset = LTI_OFFSET;		 /* bit 0~7: lti size */
	data[2].offset = LTI_OFFSET + 0x10;	 /* bit 0~7: cstm_coeff0, bit 16~23: cstm_coeff1 */
	data[3].offset = LTI_OFFSET + 0x14;	 /* bit 0~7: cstm_coeff2, bit 16~23: cstm_coeff3 */
	data[4].offset = LTI_OFFSET + 0x18;	 /* bit 0~7: cstm_coeff4 */
	data[5].offset = LTI_OFFSET + 0x1c;	 /* bit 0~3: fir_gain */
	data[6].offset = LTI_OFFSET + 0x20;	 /* bit 0~9: cor_th */
	data[7].offset = LTI_OFFSET + 0x24;	 /* bit 0~7: diff_offset, bit 16~20:diff_slope */
	data[8].offset = LTI_OFFSET + 0x28;	 /* bit 0~4: edge_gain */
	data[9].offset = LTI_OFFSET + 0x2c;	 /* bit 0~7: core_x, bit 16~23: clip_y, bit 28~30: peak_limmit */
	data[10].offset = LTI_OFFSET + 0x30; /* bit 0~7: win_expansion */
	data[11].offset = LTI_OFFSET + 0x34; /* bit 0~7: edge_level_th */
}

int de21x_set_lti(const char *data, int size)
{
	int ret;
	UNUSED(size);
	struct lti_sharp *lti = (struct lti_sharp *)data;
	struct register_data *rdata = malloc(sizeof(struct register_data) * LTI_REG_NUM);
	get_lti_register_offset(rdata);
	ret = de20x_get_registers(rdata, LTI_REG_NUM);
	if (ret) {
		free(rdata);
		return ret;
	}

	rdata[0].value &= 0xfffefefe;
	rdata[0].value |= (!!lti->enable) | (((unsigned int)(!!lti->sel)) << 8) | ((unsigned int)!!lti->nolinear_limmit_en) << 16;
	// TODO
	// rdata[1].value
	// rdata[1].value
	rdata[1].value = rdata[0].value;

	rdata[2].value &= 0xff00ff00;
	rdata[2].value |= (((int)lti->cstm_coeff1) << 16) + lti->cstm_coeff0;
	rdata[3].value &= 0xff00ff00;
	rdata[3].value |= (((int)lti->cstm_coeff3) << 16) + lti->cstm_coeff2;
	rdata[4].value &= 0xffffff00;
	rdata[4].value |= lti->cstm_coeff4;
	rdata[5].value &= 0xfffffff0;
	rdata[5].value |= lti->fir_gain;
	rdata[6].value &= 0xfffffc00;
	rdata[6].value |= lti->cor_th;
	rdata[7].value &= 0xff00ff00;
	rdata[7].value |= ((int)lti->diff_slope) << 16 | lti->diff_offset;
	rdata[8].value = lti->edge_gain;
	rdata[9].value &= 0x8f00ff00;
	rdata[9].value |= lti->core_x | (((unsigned int)lti->clip_y) << 16) | (((unsigned int)lti->peak_limmit) << 28);
	rdata[10].value &= 0xffffff00;
	rdata[10].value |= lti->win_expansion;
	rdata[11].value &= 0xffffff00;
	rdata[11].value |= lti->edge_level_th;

	// TODO
	// rdata[12].value
	// rdata[12].value
	// rdata[13].value
	// rdata[13].value
	ret = de20x_set_registers(rdata, LTI_REG_NUM, 0);
	free(rdata);
	return ret;
}

int de21x_get_lti(char *data, int size)
{
	int ret;
	UNUSED(size);
	struct lti_sharp *lti = (struct lti_sharp *)data;
	struct register_data *rdata = malloc(sizeof(struct register_data) * LTI_REG_NUM);
	get_lti_register_offset(rdata);
	ret = de20x_get_registers(rdata, LTI_REG_NUM);
	if (ret) {
		free(rdata);
		return ret;
	}

	lti->enable = (rdata[0].value) & 0x1;
	lti->sel = !!(rdata[0].value & 0x100);
	lti->nolinear_limmit_en = !!(rdata[0].value & 0x10000);
	// TODO
	lti->cstm_coeff0 = rdata[2].value & 0xff;
	lti->cstm_coeff1 = (rdata[2].value >> 16) & 0xff;
	lti->cstm_coeff2 = rdata[3].value & 0xff;
	lti->cstm_coeff3 = (rdata[3].value >> 16) & 0xff;
	lti->cstm_coeff4 = rdata[4].value & 0xff;
	lti->fir_gain = rdata[5].value & 0xf;
	lti->cor_th = rdata[6].value & 0x3ff;
	lti->diff_offset = rdata[7].value & 0xff;
	lti->diff_slope = (rdata[7].value >> 16) & 0x1f;
	lti->edge_gain = rdata[8].value & 0x1f;
	lti->core_x = rdata[9].value & 0xff;
	lti->clip_y = (rdata[9].value >> 16) & 0xff;
	lti->peak_limmit = (rdata[9].value >> 28) & 0x07;
	lti->win_expansion = rdata[10].value & 0xff;
	lti->edge_level_th = rdata[11].value & 0xff;
	// TODO
	free(rdata);
	return ret;
}

// ------------------------------------------------------------------------------------------//
//                                        PEAK                                               //
// ------------------------------------------------------------------------------------------//
#define PEAK_OFFSET	 0x06C00 /* PEAKING offset based on RTMX */
#define PEAK_REG_NUM 12

struct peak_sharp {
	int id;
	char enable;
	char gain;
	char neg_gain;
	char hp_ratio;
	char bp0_ratio;
	char bp1_ratio;
	char dif_up;
	char corth;
	char beta;
} __attribute__((packed));

static void get_peak_register_offset(struct register_data *data)
{
	data[0].offset = PEAK_OFFSET; /* enable */
	data[1].offset = PEAK_OFFSET + 0x04;
	data[2].offset = PEAK_OFFSET + 0x08;
	data[3].offset = PEAK_OFFSET + 0x0c;
	data[4].offset = PEAK_OFFSET + 0x10; /* hp_ratio; bp0_ratio; bp1_ratio; */
	data[5].offset = PEAK_OFFSET + 0x14;
	data[6].offset = PEAK_OFFSET + 0x18;
	data[7].offset = PEAK_OFFSET + 0x1c;
	data[8].offset = PEAK_OFFSET + 0x20;  /* gain */
	data[9].offset = PEAK_OFFSET + 0x24;  /* dif_up; beta */
	data[10].offset = PEAK_OFFSET + 0x28; /* neg_gain */
	data[11].offset = PEAK_OFFSET + 0x2c; /* corth */
}

int de21x_set_peak(const char *data, int size)
{
	int ret;
	UNUSED(size);
	struct peak_sharp *peak = (struct peak_sharp *)data;
	struct register_data *rdata = malloc(sizeof(struct register_data) * PEAK_REG_NUM);
	get_peak_register_offset(rdata);
	ret = de20x_get_registers(rdata, PEAK_REG_NUM);
	if (ret) {
		free(rdata);
		return ret;
	}

	rdata[0].value &= 0xfffffffe;
	rdata[0].value |= !!peak->enable;
	// TODO
	rdata[4].value &= 0xff000000;
	rdata[4].value |= (peak->hp_ratio << 16) + (peak->bp0_ratio << 8) + peak->bp1_ratio;
	// TODO
	rdata[8].value &= 0xffffff00;
	rdata[8].value |= peak->gain;
	rdata[9].value &= 0xff000000;
	rdata[9].value |= (peak->dif_up << 16) + peak->beta;
	rdata[10].value &= 0xffffffa0;
	rdata[10].value |= peak->neg_gain;
	rdata[11].value &= 0xffffff00;
	rdata[11].value |= peak->corth;

	ret = de20x_set_registers(rdata, PEAK_REG_NUM, 0);
	free(rdata);
	return ret;
}

int de21x_get_peak(char *data, int size)
{
	int ret;
	UNUSED(size);
	struct peak_sharp *peak = (struct peak_sharp *)data;
	struct register_data *rdata = malloc(sizeof(struct register_data) * PEAK_REG_NUM);
	get_peak_register_offset(rdata);
	ret = de20x_get_registers(rdata, PEAK_REG_NUM);

	peak->enable = (rdata[0].value) & 0x1;
	// TODO
	peak->hp_ratio = (rdata[4].value >> 16) & 0x3f;
	peak->bp0_ratio = (rdata[4].value >> 8) & 0x3f;
	peak->bp1_ratio = (rdata[4].value) & 0x3f;
	// TODO
	peak->gain = rdata[8].value & 0xff;
	peak->dif_up = (rdata[9].value >> 16) & 0xff;
	peak->beta = rdata[9].value & 0xff;
	peak->neg_gain = rdata[10].value & 0x3f;
	peak->corth = rdata[11].value & 0xff;

	free(rdata);
	return ret;
}

// ------------------------------------------------------------------------------------------//
//                                        FTD                                                //
// ------------------------------------------------------------------------------------------//
int de21x_set_ftd(const char *data, int size)
{
	const struct hardware_data *hwdat = pq_hardware_data();
	unsigned long arg[4] = {0};

	if (size < sizeof(ftd_module_param_t)) {
		dloge("packet size error, size=%d sizeof(para)=%zu", size, sizeof(ftd_module_param_t));
		return -1;
	}
	dloge("ftd packet size=%d sizeof(para)=%zu", size, sizeof(ftd_module_param_t));
	ftd_module_param_t *ftd = malloc(sizeof(ftd_module_param_t));
	memcpy(ftd, data, sizeof(ftd_module_param_t));

	arg[0] = (unsigned long)PQ_FTD;
	arg[1] = (unsigned long)hwdat->port;
	arg[2] = (unsigned long)ftd;
	arg[3] = (unsigned long)sizeof(ftd_module_param_t);

	int ret = ioctl(get_dispdev_fd(), DISP_PQ_PROC, (unsigned long)arg);
	if (ret) {
		dloge("DISP_PQ_PROC PQ_FTD failed: %d port=%d", ret, hwdat->port);
		free(ftd);
		return -1;
	}

	free(ftd);
	return 0;
}

int de21x_get_ftd(char *data, int size)
{
	const struct hardware_data *hwdat = pq_hardware_data();
	unsigned long arg[4] = {0};

	if (size < sizeof(ftd_module_param_t)) {
		dloge("packet size error, size=%d sizeof(para)=%zu", size, sizeof(ftd_module_param_t));
		return -1;
	}
	dloge("ftd packet size=%d sizeof(para)=%zu", size, sizeof(ftd_module_param_t));
	ftd_module_param_t *ftd = malloc(sizeof(ftd_module_param_t));
	memset(ftd, 0, sizeof(ftd_module_param_t));
	ftd->id = FTD_CTRL;

	arg[0] = (unsigned long)PQ_FTD;
	arg[1] = (unsigned long)hwdat->port | (1 << 4);
	arg[2] = (unsigned long)ftd;
	arg[3] = (unsigned long)sizeof(ftd_module_param_t);

	int ret = ioctl(get_dispdev_fd(), DISP_PQ_PROC, (unsigned long)arg);
	if (ret) {
		dloge("DISP_PQ_PROC PQ_FTD failed: %d port=%d", ret, hwdat->port);
		free(ftd);
		return -1;
	}
	memcpy(data, ftd, sizeof(ftd_module_param_t));
	free(ftd);
	return 0;
}

// ------------------------------------------------------------------------------------------//
//                                        DLC                                                //
// ------------------------------------------------------------------------------------------//
int de21x_set_dlc(const char *data, int size)
{
	const struct hardware_data *hwdat = pq_hardware_data();
	unsigned long arg[4] = {0};

	if (size < sizeof(dlc_module_param_t)) {
		dloge("packet size error, size=%d sizeof(para)=%zu", size, sizeof(dlc_module_param_t));
		return -1;
	}
	dloge("dlc packet size=%d sizeof(para)=%zu", size, sizeof(dlc_module_param_t));
	dlc_module_param_t *dlc = malloc(sizeof(dlc_module_param_t));
	memcpy(dlc, data, sizeof(dlc_module_param_t));

	arg[0] = (unsigned long)PQ_DLC;
	arg[1] = (unsigned long)hwdat->port;
	arg[2] = (unsigned long)dlc;
	arg[3] = (unsigned long)sizeof(dlc_module_param_t);

	int ret = ioctl(get_dispdev_fd(), DISP_PQ_PROC, (unsigned long)arg);
	if (ret) {
		dloge("DISP_PQ_PROC PQ_DLC failed: %d port=%d", ret, hwdat->port);
		free(dlc);
		return -1;
	}

	free(dlc);
	return 0;
}

int de21x_get_dlc(char *data, int size)
{
	const struct hardware_data *hwdat = pq_hardware_data();
	unsigned long arg[4] = {0};

	if (size < sizeof(dlc_module_param_t)) {
		dloge("packet size error, size=%d sizeof(para)=%zu", size, sizeof(dlc_module_param_t));
		return -1;
	}
	dloge("dlc packet size=%d sizeof(para)=%zu", size, sizeof(dlc_module_param_t));

	dlc_module_param_t *dlc = malloc(sizeof(dlc_module_param_t));
	memset(dlc, 0, sizeof(dlc_module_param_t));
	dlc->id = DLC_CTRL;

	arg[0] = (unsigned long)PQ_DLC;
	arg[1] = (unsigned long)hwdat->port | (1 << 4);
	arg[2] = (unsigned long)dlc;
	arg[3] = (unsigned long)sizeof(dlc_module_param_t);

	int ret = ioctl(get_dispdev_fd(), DISP_PQ_PROC, (unsigned long)arg);
	if (ret) {
		dloge("DISP_PQ_PROC PQ_DLC failed: %d port=%d", ret, hwdat->port);
		free(dlc);
		return -1;
	}

	memcpy(data, dlc, sizeof(dlc_module_param_t));
	free(dlc);
	return 0;
}

// ------------------------------------------------------------------------------------------//
//                                        CTC                                                //
// ------------------------------------------------------------------------------------------//
int de21x_set_ctc(const char *data, int size)
{
	int i, tmp_val;
	unsigned char char_tmp;
	const struct hardware_data *hwdat = pq_hardware_data();
	unsigned long arg[4] = {0};

	if (size < sizeof(ctc_param_t)) {
		return -1;
	}
	ctc_param_t *ctc = malloc(sizeof(ctc_param_t));
	memcpy(ctc, data, sizeof(ctc_param_t));

	for (i = 0; i < 3; i++) {
		if (ctc->value[4 + i] < 0) {
			tmp_val = -ctc->value[4 + i];
			char_tmp = tmp_val & 0xff;
			char_tmp = ~char_tmp;
			tmp_val &= 0xffffff00;
			tmp_val |= char_tmp;
			tmp_val++;
			tmp_val |= 1 << 8;
			ctc->value[4 + i] = tmp_val;
		}
	}

	arg[0] = (unsigned long)PQ_CTC;
	arg[1] = (unsigned long)hwdat->port;
	arg[2] = (unsigned long)ctc;
	arg[3] = (unsigned long)sizeof(ctc_param_t);

	int ret = ioctl(get_dispdev_fd(), DISP_PQ_PROC, (unsigned long)arg);
	if (ret) {
		dloge("DISP_PQ_PROC PQ_CTC failed: %d port=%d", ret, hwdat->port);
		free(ctc);
		return -1;
	}

	free(ctc);
	return 0;
}

int de21x_get_ctc(char *data, int size)
{
	const struct hardware_data *hwdat = pq_hardware_data();
	unsigned long arg[4] = {0};
	int i, tmp_val;
	unsigned char char_tmp;

	if (size < sizeof(ctc_param_t)) {
		dloge("packet size error, size=%d sizeof(para)=%zu", size, sizeof(ctc_param_t));
		return -1;
	}

	ctc_param_t *ctc = malloc(sizeof(ctc_param_t));
	memset(ctc, 0, sizeof(ctc_param_t));
	ctc->id = CTC_CTRL;

	arg[0] = (unsigned long)PQ_CTC;
	arg[1] = (unsigned long)hwdat->port | (1 << 4);
	arg[2] = (unsigned long)ctc;
	arg[3] = (unsigned long)sizeof(ctc_param_t);
	int ret = ioctl(get_dispdev_fd(), DISP_PQ_PROC, (unsigned long)arg);
	if (ret) {
		dloge("DISP_PQ_PROC PQ_CTC failed: %d port=%d", ret, hwdat->port);
		free(ctc);
		return -1;
	}

	for (i = 0; i < 3; i++) {
		if (ctc->value[4 + i] >> 8 & 0x01) {
			ctc->value[4 + i] &= ~(1 << 8);
			ctc->value[4 + i]--;
			tmp_val = ctc->value[4 + i];
			char_tmp = tmp_val & 0xff;
			char_tmp = ~char_tmp;
			tmp_val &= 0xffffff00;
			tmp_val |= char_tmp;
			ctc->value[4 + i] = -tmp_val;
		}
	}

	memcpy(data, ctc, sizeof(ctc_param_t));
	free(ctc);
	return 0;
}
