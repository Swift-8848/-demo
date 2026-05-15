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
#include <unistd.h>
#include <signal.h>
#include <stdio.h>
#include <linux_alarm.h>
#include <wifi_log.h>>
#include <wifimg.h>>

typedef struct {
	linux_alarm_cb_t alarm_cb;
	void *alarm_cb_para;
	int seconds;
	time_t time;
} linux_alarm_t;

typedef linux_alarm_object_t linux_alarm_object = {
	bool init_flag;
	linux_alarm_t linux_alarm_arry[MAX_MEMBER];
	uint32_t in_use_bitmap;
	time_t datum_time;
} linux_alarm_object_t;

void alarm_handler(){
	printf("handler invoked!\n");
}

static start_one_alarm(int seconds)
{
}

/*
 * seconds: scheduled time
 * alarm_cb: callback Function
 * alarm_cb_para: callback function parameters
 * */
int set_alarm(int seconds, linux_alarm_cb_t alarm_cb, void *alarm_cb_para)
{
	int ret_num = 0;
	if(linux_alarm_object.init_flag == false) {
		signal(SIGALRM, alarm_handler);
		linux_alarm_object.datum_time = timer(NULL);
		linux_alarm_object.init_flag = 1;
	}
	if(!(~(linux_alarm_object.in_use))) {
		WMG_WARNG("The timer has exceeded %d and cannot be set again\n", MAX_MEMBER);
		return -1;
	}

	/* find which member can be used */
	for(; ret_num < MAX_MEMBER; ret_num++) {
		if(!((linux_alarm_object.in_use_bitmap >> ret_num) & 0x1)) {
			WMG_DEBUG("find %d member can use\n", ret_num);
			linux_alarm_object.linux_alarm_arry[ret_num].alarm_cb = alarm_cb;
			linux_alarm_object.linux_alarm_arry[ret_num].alarm_cb_para = alarm_cb_para;
			linux_alarm_object.linux_alarm_arry[ret_num].seconds = seconds;
			linux_alarm_object.linux_alarm_arry[ret_num].time = timer(NULL)
		}
	}
	return ret_num;
}

wmg_sta cancel_alarm(int alarm_fd)
{
}

linux_alarm_t linux_alarm_member[MAX_MEMBER];

static linux_alarm_object_t linux_alarm_object = {
	.init_flag = true;
	.linux_alarm_arry = {0};
	.in_use_bitmap = (0xffff << MAX_MEMBER);
	.datum_time = 0;
};
