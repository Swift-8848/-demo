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

#include <sys/wait.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>

#include "bootanimation.h"

#include <libubox/uloop.h>

static struct uloop_process boot_play_proc;
static struct uloop_process music_play_proc;
#ifdef COMPLETE_TIMEOUT
static struct uloop_timeout exit_timer;
#define EXIT_TIMEOUT	(COMPLETE_TIMEOUT*1000)
#endif

#define MUSIC_PLAY		"/sbin/music-play"
#define MUSIC_PLAY_BOOT		"/usr/res/boot-play/boot.mp3"
#define MUSIC_PLAY_SHUTDOWN	"/usr/res/boot-play/poweroff.mp3"

static void
signal_shutdown(int signal, siginfo_t *siginfo, void *data)
{
	LOG("boot-play shutdown\n");
	fflush(stderr);
	sync();
	if (boot_play_proc.pid != 0)
		kill(boot_play_proc.pid, SIGKILL);
	if (music_play_proc.pid != 0)
		kill(music_play_proc.pid, SIGKILL);
	exit(0);
}

static struct sigaction sa_shutdown = {
	.sa_sigaction = signal_shutdown,
	.sa_flags = SA_SIGINFO
};

static void
music_play_cb(struct uloop_process *proc, int ret)
{
	proc->pid = 0;
	LOG("music-play complete\n");
	if (!boot_play_proc.pid)
		kill(getpid(), SIGTERM);
#ifdef COMPLETE_MUSIC
	kill(getpid(), SIGTERM);
#endif
}
static void
music_play(void)
{
	char *music_play[] = {MUSIC_PLAY, MUSIC_PLAY_BOOT, NULL};

	if (access(MUSIC_PLAY_BOOT, F_OK) != 0)
		return ;

	LOG("- music-play -\n");

	music_play_proc.cb = music_play_cb;
	music_play_proc.pid = fork();
	if (!music_play_proc.pid) {
		int fd;
		fd = open("/dev/null", O_RDWR);
		if (fd > -1) {
			dup2(fd, STDIN_FILENO);
			dup2(fd, STDOUT_FILENO);
			dup2(fd, STDERR_FILENO);
			if (fd > STDERR_FILENO)
				close(fd);
		}
		setpriority(PRIO_PROCESS, 0, BOOT_MUSIC_PRIORITY);
		execvp(music_play[0], music_play);
		ERROR("Failed to start boot-play\n");
		exit(-1);
	}
	if (music_play_proc.pid <= 0) {
		ERROR("Failed to start new music-play instance\n");
		return;
	}
	uloop_process_add(&music_play_proc);
}

static void
boot_play_cb(struct uloop_process *proc, int ret)
{
	proc->pid = 0;
	LOG("boot-play complete\n");
	if (!music_play_proc.pid)
		kill(getpid(), SIGTERM);
#ifdef COMPLETE_ANIMATION
	kill(getpid(), SIGTERM);
#endif
}
static void
boot_play(void)
{
	LOG("- boot-play -\n");

	boot_play_proc.cb = boot_play_cb;

	boot_play_proc.pid = fork();
	if (!boot_play_proc.pid) {
		bootanimation();
		LOG("bootanimation exit!\n");
		exit(0);
	}
	if (boot_play_proc.pid <= 0) {
		ERROR("Failed to start new boot-play instance\n");
		return;
	}
	uloop_process_add(&boot_play_proc);
}
#ifdef COMPLETE_TIMEOUT
static void
exit_timer_cb(struct uloop_timeout *t)
{
	LOG("- boot-play timeout -\n");
	kill(getpid(), SIGTERM);
}
#endif
int
main(int argc, char **argv)
{
	if (argc != 2)
		return -1;
	if (!strcmp("shutdown", argv[1])) {
		printf("boot-play shutdown!\n");
		char *music_play[] = {MUSIC_PLAY, MUSIC_PLAY_SHUTDOWN, NULL};

		setpriority(PRIO_PROCESS, 0, BOOT_MUSIC_PRIORITY);
		execvp(music_play[0], music_play);
		ERROR("Failed to start boot-play\n");
		exit(-1);
	} else if (!strcmp("boot", argv[1])) {
		ulog_open(ULOG_KMSG, LOG_DAEMON, "boot-play");

		sigaction(SIGTERM, &sa_shutdown, NULL);
		sigaction(SIGUSR1, &sa_shutdown, NULL);
		sigaction(SIGUSR2, &sa_shutdown, NULL);

		uloop_init();

		boot_play();
		music_play();
#ifdef COMPLETE_TIMEOUT
		exit_timer.cb = exit_timer_cb;
		uloop_timeout_set(&exit_timer, EXIT_TIMEOUT);
		uloop_timeout_add(&exit_timer);
#endif

		uloop_run();
		uloop_done();
	} else {
		fprintf(stderr, "[boot-play] unknow arg.\n");
	}

	return 0;
}
