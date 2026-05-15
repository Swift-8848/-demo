#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/time.h>

#define KEY_GPIO 359      // 你验证过的引脚编号
#define LED_GPIO 358
#define REC_PROGRAM "/mnt/extsd/sample_vi2venc2muxer"
#define REC_CONF    "/mnt/extsd/vi2venc2muxer.conf"

volatile sig_atomic_t running = 1;

void signal_handler(int sig) { running = 0; }

int main() {
    signal(SIGINT, signal_handler);
    
    // 1. 导出按键 GPIO
    system("echo 359 > /sys/class/gpio/export 2>/dev/null");
    system("echo in > /sys/class/gpio/gpio359/direction");
    
    // 2. 导出 LED GPIO
    system("echo 358 > /sys/class/gpio/export 2>/dev/null");
    system("echo out > /sys/class/gpio/gpio358/direction");

    int fd = open("/sys/class/gpio/gpio359/value", O_RDONLY);
    int is_recording = 0;
    int last_val = 1; // 假设未按下是 1 (高电平)

    printf("--- Direct GPIO Controller Started ---\n");

    while (running) {
        char buf;
        lseek(fd, 0, SEEK_SET); // 重置文件指针
        read(fd, &buf, 1);
        int val = buf - '0';

        // 检测下降沿 (1 -> 0 代表按下)
        if (last_val == 1 && val == 0) {
            printf("[EVENT] Button Pressed!\n");
            if (!is_recording) {
                system("echo 1 > /sys/class/gpio/gpio358/value"); // LED ON
                system(REC_PROGRAM " -path " REC_CONF " &");
                is_recording = 1;
            } else {
                system("echo 0 > /sys/class/gpio/gpio358/value"); // LED OFF
                system("killall -SIGINT sample_vi2venc2muxer");
                is_recording = 0;
            }
            usleep(500000); // 简单的软件消抖
        }
        
        last_val = val;
        usleep(50000); // 轮询频率 20Hz
    }

    printf("Cleaning up...\n");
    system("echo 0 > /sys/class/gpio/gpio358/value");
    close(fd);
    return 0;
}
