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
#include <semaphore.h>
#include <stdlib.h>
#include <pthread.h>
#include "g2d_interface.h"
#include "tiny_player.h"
#include "hw_rotate.h"



static tiny_player_ctrl_t tiny_player_ctrl;

static pthread_t data_pthread_id = 0;
static pthread_t decode_pthread_id = 0;
static pthread_t display_pthread_id = 0;

static sem_t data_start_sem;
static sem_t data_finish_sem;
static sem_t decode_start_sem;
static sem_t decode_finish_sem;
static sem_t display_start_sem;
static sem_t display_finish_sem;
static sem_t player_status_sem;

int data_busy;
int dec_busy;
int disp_busy;

// static pthread_cond_t  data_wait_cond = PTHREAD_COND_INITIALIZER;
// static pthread_mutex_t data_wait_mutex;
// static pthread_cond_t  decode_wait_cond = PTHREAD_COND_INITIALIZER;
// static pthread_mutex_t decode_wait_mutex;
// static pthread_cond_t  display_wait_cond = PTHREAD_COND_INITIALIZER;
// static pthread_mutex_t display_wait_mutex;

// //休眠指定线程
// static void thread_down(pthread_mutex_t *mutex, pthread_cond_t *cond)
// {
// 	pthread_mutex_lock(mutex);
// 	pthread_cond_wait(cond, mutex);
// 	pthread_mutex_unlock(mutex);
// }

// //唤醒指定线程
// static void thread_up(pthread_mutex_t *mutex, pthread_cond_t *cond)
// {
// 	pthread_mutex_lock(mutex);
// 	pthread_cond_signal(cond);
// 	pthread_mutex_unlock(mutex);
// }

static int player_layer_init(void)
{
    layer_init();
    tiny_player_ctrl.h_layer[0] = layer_request_by_id(1, 0); //调试用，可能会有frambuffer在显示，覆盖住视频图层
    layer_release(tiny_player_ctrl.h_layer[0]);
    return 0;
}

static int player_layer_request(void)
{
    for(int i=0; i<tiny_player_ctrl.channel_num; i++)
    {
        tiny_player_ctrl.h_layer[i] = layer_request_by_id(0, i);
        // layer_set_enable(tiny_player_ctrl.h_layer[i], 0);
        // printf("tiny_player_ctrl.h_layer[i] = 0x%x\n",tiny_player_ctrl.h_layer[i]);
    }
    return 0;
}

static int player_layer_set_scn_win(void)
{
    layer_rect_t rect;
    int width  = 0;
    int height = 0;
    if(tiny_player_ctrl.rotate == TINY_PLAYER_ROTATE_0 || tiny_player_ctrl.rotate == TINY_PLAYER_ROTATE_180)
    {
        layer_get_lcd_size(&width, &height);
    }
    else
    {
        layer_get_lcd_size(&height, &width);
    }

    switch(tiny_player_ctrl.channel_num)
    {
        case 1:
        {
            rect.x = 0;
            rect.y = 0;
            rect.width  = width;
            rect.height = height;
            layer_set_scn_rect(tiny_player_ctrl.h_layer[0], &rect);
             break;
        }
        case 2:
        {
            rect.x = 0;
            rect.y = 0;
            rect.width  = width/2;
            rect.height = height;
            layer_set_scn_rect(tiny_player_ctrl.h_layer[0], &rect);
            rect.x = width/2;
            rect.y = 0;
            rect.width  = width/2;
            rect.height = height;
            layer_set_scn_rect(tiny_player_ctrl.h_layer[1], &rect);
            break;
        }
        case 4:
        {
            rect.x = 0;
            rect.y = 0;
            rect.width  = width/2;
            rect.height = height/2;
            layer_set_scn_rect(tiny_player_ctrl.h_layer[0], &rect);
            rect.x = width/2;
            rect.y = 0;
            rect.width  = width/2;
            rect.height = height/2;
            layer_set_scn_rect(tiny_player_ctrl.h_layer[1], &rect);
            rect.x = 0;
            rect.y = height/2;
            rect.width  = width/2;
            rect.height = height/2;
            layer_set_scn_rect(tiny_player_ctrl.h_layer[2], &rect);
            rect.x = width/2;
            rect.y = height/2;
            rect.width  = width/2;
            rect.height = height/2;
            layer_set_scn_rect(tiny_player_ctrl.h_layer[3], &rect);
            break;
        }
        default:
        break;
    }

    if(tiny_player_ctrl.rotate == TINY_PLAYER_ROTATE_0)
    {
        return 0;
    }
    else if(tiny_player_ctrl.rotate == TINY_PLAYER_ROTATE_90)
    {

    }
    else if(tiny_player_ctrl.rotate == TINY_PLAYER_ROTATE_180)
    {

    }
    else if(tiny_player_ctrl.rotate == TINY_PLAYER_ROTATE_270)
    {

    }
    return 0;
}

static int player_layer_set_fb(int channel_index, video_frame_para_t *para)
{

    hw_rotate_frame(para, tiny_player_ctrl.rotate);

	tiny_player_ctrl.layer_fb_info[channel_index].use_phyaddr = 0;
	tiny_player_ctrl.layer_fb_info[channel_index].fd = para->fd;
	// tiny_player_ctrl.layer_fb_info[channel_index].phyaddr[0] = para->addr[0];
	// tiny_player_ctrl.layer_fb_info[channel_index].phyaddr[1] = para->addr[1];
	// tiny_player_ctrl.layer_fb_info[channel_index].phyaddr[2] = para->addr[2];
	tiny_player_ctrl.layer_fb_info[channel_index].width  = para->width;
	tiny_player_ctrl.layer_fb_info[channel_index].height = para->height;
    tiny_player_ctrl.layer_fb_info[channel_index].crop.x = para->crop.x;
	tiny_player_ctrl.layer_fb_info[channel_index].crop.y = para->crop.y;
	tiny_player_ctrl.layer_fb_info[channel_index].crop.width  = para->crop.w;
	tiny_player_ctrl.layer_fb_info[channel_index].crop.height = para->crop.h;
	tiny_player_ctrl.layer_fb_info[channel_index].format = DISP_FORMAT_YUV420_P;//layer_format_to_de(para->format);

    {
        unsigned int x = tiny_player_ctrl.zoom_rect.x;
        unsigned int y = tiny_player_ctrl.zoom_rect.y;
        unsigned int width = tiny_player_ctrl.zoom_rect.width;
        unsigned int height = tiny_player_ctrl.zoom_rect.height;
        if(((x + width) != 0) && ((y + height) != 0))
        {
            if(((x + width)< para->crop.w) && ((y + height) < para->crop.h))
            {
                tiny_player_ctrl.layer_fb_info[channel_index].crop.x = para->crop.x + x;
                tiny_player_ctrl.layer_fb_info[channel_index].crop.y = para->crop.y + y;
                tiny_player_ctrl.layer_fb_info[channel_index].crop.width  = width;
                tiny_player_ctrl.layer_fb_info[channel_index].crop.height = height;
            }
        }
    }

	layer_set_src_rect(tiny_player_ctrl.h_layer[channel_index], (layer_rect_t*)&tiny_player_ctrl.layer_fb_info[channel_index].crop);
	layer_set_fb(tiny_player_ctrl.h_layer[channel_index], &tiny_player_ctrl.layer_fb_info[channel_index]);

    return 0;
}

static int player_get_status(void)
{
    int status;

	status = tiny_player_ctrl.status;
    //sem
	return status;
}

//提交数据任务
static void* data_task_sync(void *arg)
{
    __u8 err;
    int ret;
    while(1)
    {
        // printf("data down!\n");
		// thread_down(&data_wait_mutex, &data_wait_cond);
        data_busy = 0;
        sem_wait(&data_start_sem);
        data_busy = 1;
        if(player_get_status() == PLAYER_STOP)
        {
            goto data_task_exit;
        }
        while(1)
        {
            ret = vdecoder_submit_frame(tiny_player_ctrl.h_video[tiny_player_ctrl.submit_index],\
                                        tiny_player_ctrl.submit_buf,\
                                        tiny_player_ctrl.submit_len,\
                                        tiny_player_ctrl.submit_start_flag,\
                                        tiny_player_ctrl.submit_finish_flag);
            if(ret == 0)
            {
                break;
            }

            //sbm buffer满
            if(ret == -2)
            {
                sem_post(&decode_start_sem);
                sem_wait(&decode_finish_sem);
            }

            if(player_get_status() == PLAYER_STOP)
            {
                sem_post(&data_finish_sem);
                goto data_task_exit;
            }
            usleep(50000);

        }
        // thread_up(&decode_wait_mutex, &decode_wait_cond);

        sem_post(&decode_start_sem);
        sem_wait(&decode_finish_sem);
		sem_post(&data_finish_sem);
    }

data_task_exit:
    data_busy = 0;
    printf("data_task exit!\n");
    pthread_exit(0);
}

//解码任务
static void* decode_task_sync(void *arg)
{
    int ret;
    while(1)
    {
        // printf("decode down!\n");
		// thread_down(&decode_wait_mutex, &decode_wait_cond);
		dec_busy = 0;
        sem_wait(&decode_start_sem);
        dec_busy = 1;

        if(player_get_status() == PLAYER_STOP)
        {
            goto decode_task_exit;
        }

        sem_wait(&display_finish_sem);
        for(int i=0; i<tiny_player_ctrl.channel_num; i++)
        {
            ret = vdecoder_decode_frame(tiny_player_ctrl.h_video[i]);
            log_dbg("decode ret=%d", ret);
        }
        sem_post(&decode_finish_sem);
        sem_post(&display_start_sem);
		// thread_up(&display_wait_mutex, &display_wait_cond);
    }

decode_task_exit:
    dec_busy = 0;
    printf("decode_task exit!\n");
    pthread_exit(0);
}

//显示任务
static void* display_task_sync(void *arg)
{
    int ret = 0;
    static g_first_frame = 0;
    video_frame_para_t pic_para;
    time_t next_time = 0, cur_time = 0, eplpsed_time = 1000 / tiny_player_ctrl.fps * 1000;

    while(1)
    {
		// printf("disp down!\n");
		// thread_down(&display_wait_mutex, &display_wait_cond);
		disp_busy = 0;
        sem_wait(&display_start_sem);
        disp_busy = 1;

        if(player_get_status() == PLAYER_STOP)
        {
            goto display_task_exit;
        }

        for(int i=0; i<tiny_player_ctrl.channel_num; i++)
        {
            memset(&pic_para, 0, sizeof(video_frame_para_t));
            ret = vdecoder_request_frame(tiny_player_ctrl.h_video[i], &pic_para);
            if(ret > 0)
            {
                log_dbg("");
                while (1) {
		    cur_time = GetNowUs();
		    if (cur_time >= next_time) {
			next_time = cur_time + eplpsed_time;
			break;
		    }
                    usleep(2000);
		}
                log_dbg("");
                player_layer_set_fb(i, &pic_para);
                layer_set_enable(tiny_player_ctrl.h_layer[i], 1);
		/* for timing statistic */
                if (g_first_frame == 0) {
                    g_first_frame++;
                    fprintf(stderr, "first frame\n");
		}
                ret = vdecoder_release_frame(tiny_player_ctrl.h_video[i], &pic_para);
            }
        }
		sem_post(&display_finish_sem);
    }

display_task_exit:
    disp_busy = 0;
    printf("display_task_exit!\n");
    pthread_exit(0);
}

//提交数据到解码器
int tiny_player_submit_frame(int chn_index, void *buf, unsigned int len, int is_start, int is_end)
{
    // printf("submit down!\n");
    if(tiny_player_ctrl.status == PLAYER_STOP)
    {
        return 0;
    }
    tiny_player_ctrl.submit_index = chn_index;
    tiny_player_ctrl.submit_buf = buf;
    tiny_player_ctrl.submit_len = len;
    tiny_player_ctrl.submit_start_flag  = is_start;
    tiny_player_ctrl.submit_finish_flag = is_end;

    sem_post(&data_start_sem);
    sem_wait(&data_finish_sem);

    return 0;
}

//初始化播放器
int tiny_player_init(int chn_num, int in_fmt, int out_fmt, int buf_size)
{
    memset(&tiny_player_ctrl, 0, sizeof(tiny_player_ctrl_t));
    tiny_player_ctrl.channel_num = chn_num;
    tiny_player_ctrl.fps = 30;

    mem_init();
    g2d_init();
    player_layer_init();
    player_layer_request();
    player_layer_set_scn_win();

    for(int i=0; i<chn_num; i++)
    {
        tiny_player_ctrl.h_video[i] = vdecoder_create(in_fmt, out_fmt, buf_size);
    }

    sem_init(&data_start_sem, 0, 0);
    sem_init(&data_finish_sem, 0, 0);
    sem_init(&decode_start_sem, 0, 0);
    sem_init(&decode_finish_sem, 0, 0);
    sem_init(&display_start_sem, 0, 0);
    sem_init(&display_finish_sem, 0, 1);

	pthread_create(&data_pthread_id, NULL, data_task_sync, NULL);
    pthread_create(&decode_pthread_id, NULL, decode_task_sync, NULL);
    pthread_create(&display_pthread_id, NULL, display_task_sync, NULL);

    return 0;
}

int tiny_player_set_rotate(tiny_player_rotate_e rotate)
{
    tiny_player_ctrl.rotate = rotate;
    return 0;
}

int tiny_player_set_fps(int fps)
{
    tiny_player_ctrl.fps = fps;
    return 0;
}

#if TINA_LINUX_SUPPORT
int tiny_player_set_lbc(int lbc_mode, int lbc_is_lossy, int lbc_rcen)
{
    tiny_player_ctrl.lbc_mode = lbc_mode;
    tiny_player_ctrl.lbc_is_lossy = lbc_is_lossy;
    tiny_player_ctrl.lbc_rcen = lbc_rcen;
    return 0;
}
#endif

int tiny_player_set_src_rect(int x, int y ,int width, int height)
{
    tiny_player_ctrl.zoom_rect.x = x;
    tiny_player_ctrl.zoom_rect.y = y;
    tiny_player_ctrl.zoom_rect.width = width;
    tiny_player_ctrl.zoom_rect.height  = height;
    return 0;
}

//启动播放器
int tiny_player_start(void)
{
    tiny_player_ctrl.status = PLAYER_START;
    return 0;
}

//停止播放器，释放资源
int tiny_player_stop(void)
{
    tiny_player_ctrl.status = PLAYER_STOP;
    return 0;
}

//销毁播放器
int tiny_player_exit(void)
{
    int sem_value[3] = {0};
    tiny_player_ctrl.status = PLAYER_STOP;
    while(1)
    {
        if(data_busy == 0 && dec_busy == 0 && disp_busy == 0)
        {
            break;
        }
        usleep(1000);
    }
    sem_post(&data_start_sem);
    sem_post(&decode_start_sem);
    sem_post(&display_start_sem);

    pthread_join(data_pthread_id, 0);
    pthread_join(decode_pthread_id, 0);
    pthread_join(display_pthread_id, 0);
    sem_destroy(&data_start_sem);
    sem_destroy(&data_finish_sem);
    sem_destroy(&decode_start_sem);
    sem_destroy(&decode_finish_sem);
    sem_destroy(&display_start_sem);
    sem_destroy(&display_finish_sem);
    for(int i=0; i<tiny_player_ctrl.channel_num; i++)
    {
        vdecoder_destroy(tiny_player_ctrl.h_video[i]);
        layer_set_enable(tiny_player_ctrl.h_layer[i], 0);
        layer_release(tiny_player_ctrl.h_layer[i]);
    }
    layer_exit();
    return 0;
}

