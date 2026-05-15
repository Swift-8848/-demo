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
#include "cpu_dis.h"

u32 dis_cpu_simple_head(char *buf, struct config *config)
{
	u32 blen;

	switch (config->max_cpu) {
	case CPU_NR_C8:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
			"--------------------------------------------------------"
			"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
			"-------------------------------------------------------\n"
			" %9s"//cpu0
			" %12s"//cpu1
			" %12s"//cpu2
			" %12s"//cpu3
			" %12s"//cpu4
			" %12s"//cpu5
			" %12s"//cpu6
			" %12s"//cpu7
			" %8s"//TempL
			" %8s"//TempB
			" %5s"//GPU
			" %8s"//GPUTemp
			" %8s"//NPUTemp
			" %5s"//DDR
			" %6s"//Times
			"\n",
			config->platform_info,
			"CPU0", "CPU1", "CPU2", "CPU3",
			"CPU4", "CPU5", "CPU6", "CPU7",
			"TempL", "TempB","GPU", "GPUTemp", "NPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
			"--------------------------------------------------------"
			"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
			"-------------------------------------------------------\n"
			" %9s"//cpu0
			" %12s"//cpu1
			" %12s"//cpu2
			" %12s"//cpu3
			" %12s"//cpu4
			" %12s"//cpu5
			" %12s"//cpu6
			" %12s"//cpu7
			" %8s"//TempL
			" %8s"//TempB
			" %8s"//TempM
			" %5s"//GPU
			" %8s"//GPUTemp
			" %8s"//NPUTemp
			" %5s"//DDR
			" %6s"//Times
			"\n",
			config->platform_info,
			"CPU0", "CPU1", "CPU2", "CPU3",
			"CPU4", "CPU5", "CPU6", "CPU7",
			"TempL", "TempB", "TempM", "GPU", "GPUTemp", "NPUTemp", "DDR" ,"Times");
		} else {
			blen = snprintf(buf, 512,
			"--------------------------------------------------------"
			"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
			"-------------------------------------------------------\n"
			" %9s"//CPU0
			" %12s"//CPU1
			" %12s"//CPU2
			" %12s"//CPU3
			" %12s"//CPU4
			" %12s"//CPU5
			" %12s"//CPU6
			" %12s"//CPU7
			" %8s"//Temp
			" %5s"//GPU
			" %8s"//GPUTemp
			" %5s"//DDR
			" %6s"//Times
			"\n",
			config->platform_info,
			"CPU0", "CPU1", "CPU2", "CPU3",
			"CPU4", "CPU5", "CPU6", "CPU7",
			"Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	case CPU_NR_C6:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
				"--------------------------------------------------------"
				"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
				"-------------------------------------------------------\n"
				" %9s"//cpu0
				" %12s"//cpu1
				" %12s"//cpu2
				" %12s"//cpu3
				" %12s"//cpu4
				" %12s"//cpu5
				" %8s"//TempL
				" %8s"//TempB
				" %5s"//GPU
				" %8s"//GPUTemp
				" %5s"//DDR
				" %6s"//Times
				"\n",
				config->platform_info,
				"CPU0", "CPU1", "CPU2", "CPU3",
				"CPU4", "CPU5", "TempL", "TempB", "GPU", "GPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
				"--------------------------------------------------------"
				"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
				"-------------------------------------------------------\n"
				" %9s"//cpu0
				" %12s"//cpu1
				" %12s"//cpu2
				" %12s"//cpu3
				" %12s"//cpu4
				" %12s"//cpu5
				" %8s"//TempL
				" %8s"//TempB
				" %8s"//TempM
				" %5s"//GPU
				" %8s"//GPUTemp
				" %5s"//DDR
				" %6s"//Times
				"\n",
				config->platform_info,
				"CPU0", "CPU1", "CPU2", "CPU3",
				"CPU4", "CPU5", "TempL", "TempB", "TempM", "GPU", "GPUTemp", "DDR" ,"Times");
		} else {
			blen = snprintf(buf, 512,
				"--------------------------------------------------------"
				"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
				"-------------------------------------------------------\n"
				" %9s"//CPU0
				" %12s"//CPU1
				" %12s"//CPU2
				" %12s"//CPU3
				" %12s"//CPU4
				" %12s"//CPU5
				" %8s"//Temp
				" %5s"//GPU
				" %8s"//GPUTemp
				" %5s"//DDR
				" %6s"//Times
				"\n",
				config->platform_info,
				"CPU0", "CPU1", "CPU2", "CPU3",
				"CPU4", "CPU5", "Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	case CPU_NR_C5:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
				"--------------------------------------------------------"
				"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
				"-------------------------------------------------------\n"
				" %9s"//cpu0
				" %12s"//cpu1
				" %12s"//cpu2
				" %12s"//cpu3
				" %12s"//cpu4
				" %8s"//TempL
				" %8s"//TempB
				" %5s"//GPU
				" %8s"//GPUTemp
				" %5s"//DDR
				" %6s"//Times
				"\n",
				config->platform_info,
				"CPU0", "CPU1", "CPU2", "CPU3",
				"CPU4", "TempL", "TempB", "GPU", "GPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
				"--------------------------------------------------------"
				"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
				"-------------------------------------------------------\n"
				" %9s"//cpu0
				" %12s"//cpu1
				" %12s"//cpu2
				" %12s"//cpu3
				" %12s"//cpu4
				" %8s"//TempL
				" %8s"//TempB
				" %8s"//TempM
				" %5s"//GPU
				" %8s"//GPUTemp
				" %5s"//DDR
				" %6s"//Times
				"\n",
				config->platform_info,
				"CPU0", "CPU1", "CPU2", "CPU3",
				"CPU4", "TempL", "TempB", "TempM", "GPU", "GPUTemp", "DDR" ,"Times");
		} else {
			blen = snprintf(buf, 512,
				"--------------------------------------------------------"
				"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
				"-------------------------------------------------------\n"
				" %9s"//CPU0
				" %12s"//CPU1
				" %12s"//CPU2
				" %12s"//CPU3
				" %12s"//CPU4
				" %8s"//Temp
				" %5s"//GPU
				" %8s"//GPUTemp
				" %5s"//DDR
				" %6s"//Times
				"\n",
				config->platform_info,
				"CPU0", "CPU1", "CPU2", "CPU3",
				"CPU4", "Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	case CPU_NR_C4:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------"
					"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
					"-------------------------\n"
					" %9s"//CPU0
					" %12s"//CPU1
					" %12s"//CPU2
					" %12s"//CPU3
					" %8s"//TempL
					" %8s"//TempB
					" %8s"//GPU
					" %8s"//GPUTemp
					" %5s"//DDR
					" %7s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3", "TempL", "TempB",
					"GPU", "GPUTemp", "DDR", "Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------"
					"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
					"-------------------------\n"
					" %9s"//CPU0
					" %12s"//CPU1
					" %12s"//CPU2
					" %12s"//CPU3
					" %8s"//TempL
					" %8s"//TempB
					" %8s"//TempM
					" %8s"//GPU
					" %8s"//GPUTemp
					" %5s"//DDR
					" %7s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3", "TempL", "TempB", "TempM",
					"GPU", "GPUTemp", "DDR", "Times");
		} else {
			blen = snprintf(buf, 512,
					"-------------------------"
					"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
					"-------------------------\n"
					" %9s"//CPU0
					" %12s"//CPU1
					" %12s"//CPU2
					" %12s"//CPU3
					" %8s"//Temp
					" %5s"//GPU
					" %6s"//GPUTemp
					" %5s"//DDR
					" %7s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"Temp", "GPU", "GPUTemp", "DDR", "Times");
		}
		break;
	case CPU_NR_C2:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------"
					"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
					"-------------------------\n"
					" %9s"//CPU0
					" %12s"//CPU1
					" %8s"//TempL
					" %8s"//TempB
					" %5s"//GPU
					" %6s"//GPUTemp
					" %5s"//DDR
					" %7s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1",
					"TempL", "TempB", "GPU", "GPUTemp", "DDR", "Times");
		} else {
			blen = snprintf(buf, 512,
					"-------------------------"
					"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
					"-------------------------\n"
					" %9s"//CPU0
					" %12s"//CPU1
					" %8s"//Temp
					" %5s"//GPU
					" %6s"//GPUTemp
					" %5s"//DDR
					" %7s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1",
					"Temp", "GPU", "GPUTemp", "DDR", "Times");
		}
		break;
	case CPU_NR_C1:
		blen = snprintf(buf, 512,
				"-------------------------"
				"%s CPU[x]<Freq:MHZ>-<Usage:%%>"
				"-------------------------\n"
				" %9s"//CPU0
				" %8s"//Temp
				" %5s"//GPU
				" %6s"//GPUTemp
				" %5s"//DDR
				" %7s"//Times
				"\n",
				config->platform_info,
				"CPU0",
				"Temp", "GPU", "GPUTemp", "DDR", "Times");
		break;

	default:
		printf("err: not support cpu which has %d cores\n", config->max_cpu);
		blen = -1;
		break;
	}
	return blen;
}

u32 dis_cpu_simple_content(char *buf, struct config *config, u32 blen, u32 monitor_cnt)
{
	switch (config->max_cpu) {
	case CPU_NR_C8:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  |%4d %3d%%|"//CPU5
				"  |%4d %3d%%|"//CPU6
				"  |%4d %3d%%|"//CPU7
				"  %4d "//themp
				"  %4d "//thempB
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %2d "//npu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy,
				config->cpu_freq.cpufreq_list[6], config->cpu_load[6].busy,
				config->cpu_freq.cpufreq_list[7], config->cpu_load[7].busy,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->npu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  |%4d %3d%%|"//CPU5
				"  |%4d %3d%%|"//CPU6
				"  |%4d %3d%%|"//CPU7
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %2d "//npu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy,
				config->cpu_freq.cpufreq_list[6], config->cpu_load[6].busy,
				config->cpu_freq.cpufreq_list[7], config->cpu_load[7].busy,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->npu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  |%4d %3d%%|"//CPU5
				"  |%4d %3d%%|"//CPU6
				"  |%4d %3d%%|"//CPU7
				"  %4d "//themp
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy,
				config->cpu_freq.cpufreq_list[6], config->cpu_load[6].busy,
				config->cpu_freq.cpufreq_list[7], config->cpu_load[7].busy,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C6:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  |%4d %3d%%|"//CPU5
				"  %4d "//themp
				"  %4d "//thempB
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  |%4d %3d%%|"//CPU5
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  |%4d %3d%%|"//CPU5
				"  %4d "//themp
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C5:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  %4d "//themp
				"  %4d "//thempB
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  |%4d %3d%%|"//CPU4
				"  %4d "//themp
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C4:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  %4d "//themp
				"  %4d "//thempB
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  |%4d %3d%%|"//CPU2
				"  |%4d %3d%%|"//CPU3
				"  %4d "//themp
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C2:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  %4d "//themp
				"  %4d "//thempB
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  |%4d %3d%%|"//CPU1
				"  %4d "//themp
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C1:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  %4d "//themp
				"  %4d "//thempB
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"  |%4d %3d%%|"//CPU0
				"  %4d "//themp
				"  %2d "//gpu_dvfs
				"  %2d "//gpu_temp
				"  %6d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	default:
		printf("err: not support cpu which has %d cores\n", config->max_cpu);
		blen = -1;
		break;
	}
	return blen;
}
u32 dis_cpu_complex_head(char *buf, struct config *config)
{
	u32 blen;
	switch (config->max_cpu) {
	case CPU_NR_C8:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %15s"//CPU5
					" %15s"//CPU6
					" %15s"//CPU7
					" %11s"//TempL
					" %8s"//TempB
					" %5s"//GPU
					" %8s"//GPUTemp
					" %8s"//NPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4", "CPU5", "CPU6", "CPU7",
					"TempL", "TempB","GPU", "GPUTemp", "NPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %15s"//CPU5
					" %15s"//CPU6
					" %15s"//CPU7
					" %11s"//TempL
					" %8s"//TempB
					" %8s"//TempM
					" %5s"//GPU
					" %8s"//GPUTemp
					" %8s"//NPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4", "CPU5", "CPU6", "CPU7",
					"TempL", "TempB", "TempM", "GPU", "GPUTemp", "NPUTemp", "DDR" ,"Times");
		} else {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %15s"//CPU5
					" %15s"//CPU6
					" %15s"//CPU7
					" %11s"//Temp
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4", "CPU5", "CPU6", "CPU7",
					"Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	case CPU_NR_C6:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %15s"//CPU5
					" %11s"//TempL
					" %8s"//TempB
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4", "CPU5",
					"TempL", "TempB","GPU", "GPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %15s"//CPU5
					" %11s"//TempL
					" %8s"//TempB
					" %8s"//TempM
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4", "CPU5",
					"TempL", "TempB", "TempM","GPU", "GPUTemp", "DDR" ,"Times");
		} else {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %15s"//CPU5
					" %11s"//Temp
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4", "CPU5",
					"Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	case CPU_NR_C5:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %11s"//TempL
					" %8s"//TempB
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4",
					"TempL", "TempB","GPU", "GPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %11s"//TempL
					" %8s"//TempB
					" %8s"//TempM
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4",
					"TempL", "TempB", "TempM","GPU", "GPUTemp", "DDR" ,"Times");
		} else {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %15s"//CPU4
					" %11s"//Temp
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"CPU4",
					"Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	case CPU_NR_C4:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %11s"//TempL
					" %8s"//TempB
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"TempL", "TempB","GPU", "GPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %11s"//TempL
					" %8s"//TempB
					" %8s"//TempM
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"TempL", "TempB", "TempM","GPU", "GPUTemp", "DDR" ,"Times");
		}  else {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %16s"//CPU2
					" %15s"//CPU3
					" %11s"//Temp
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1", "CPU2", "CPU3",
					"Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	case CPU_NR_C2:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %11s"//TempL
					" %8s"//TempB
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1",
					"TempL", "TempB","GPU", "GPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %11s"//TempL
					" %8s"//TempB
					" %8s"//TempM
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1",
					"TempL", "TempB", "TempM","GPU", "GPUTemp", "DDR" ,"Times");
		}  else {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %15s"//CPU1
					" %11s"//Temp
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0", "CPU1",
					"Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	case CPU_NR_C1:
		if (cpub_thermal && !cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %11s"//TempL
					" %8s"//TempB
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0",
					"TempL", "TempB","GPU", "GPUTemp", "DDR" ,"Times");
		} else if (cpum_thermal) {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %11s"//TempL
					" %8s"//TempB
					" %8s"//TempM
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0",
					"TempL", "TempB", "TempM", "GPU", "GPUTemp", "DDR" ,"Times");
		}  else {
			blen = snprintf(buf, 512,
					"-------------------------------------------------------------"
					"%s CPU[x]-------------------------------------------------------------------\n"
					"-------------------------------------------------"
					"<Freq:MHZ> <Usage:%%>-<Iowait:%%>------------------------------------------------------\n"
					" %9s"//CPU0
					" %11s"//Temp
					" %5s"//GPU
					" %8s"//GPUTemp
					" %4s"//DDR
					" %6s"//Times
					"\n",
					config->platform_info,
					"CPU0",
					"Temp", "GPU", "GPUTemp", "DDR" ,"Times");
		}
		break;
	default:
		printf("err: not support cpu which has %d cores\n", config->max_cpu);
		blen = -1;
		break;
	}
	return blen;
}
u32 dis_cpu_complex_content(char *buf, struct config *config, u32 blen, u32 monitor_cnt)
{
	switch (config->max_cpu) {
	case CPU_NR_C8:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"%5d %3d%%%3d%%\t"//CPU5
				"%5d %3d%%%3d%%\t"//CPU6
				"%5d %3d%%%3d%%\t"//CPU7
				"  %4d "//themp
				"  %4d "//thempB
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %4d "//npu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy, config->cpu_load[5].iowait,
				config->cpu_freq.cpufreq_list[6], config->cpu_load[6].busy, config->cpu_load[6].iowait,
				config->cpu_freq.cpufreq_list[7], config->cpu_load[7].busy, config->cpu_load[7].iowait,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->npu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"%5d %3d%%%3d%%\t"//CPU5
				"%5d %3d%%%3d%%\t"//CPU6
				"%5d %3d%%%3d%%\t"//CPU7
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %4d "//npu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy, config->cpu_load[5].iowait,
				config->cpu_freq.cpufreq_list[6], config->cpu_load[6].busy, config->cpu_load[6].iowait,
				config->cpu_freq.cpufreq_list[7], config->cpu_load[7].busy, config->cpu_load[7].iowait,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->npu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"%5d %3d%%%3d%%\t"//CPU5
				"%5d %3d%%%3d%%\t"//CPU6
				"%5d %3d%%%3d%%\t"//CPU7
				"  %4d "//themp
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy, config->cpu_load[5].iowait,
				config->cpu_freq.cpufreq_list[6], config->cpu_load[6].busy, config->cpu_load[6].iowait,
				config->cpu_freq.cpufreq_list[7], config->cpu_load[7].busy, config->cpu_load[7].iowait,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C6:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"%5d %3d%%%3d%%\t"//CPU5
				"  %4d "//themp
				"  %4d "//thempB
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy, config->cpu_load[5].iowait,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"%5d %3d%%%3d%%\t"//CPU5
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy, config->cpu_load[5].iowait,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"%5d %3d%%%3d%%\t"//CPU5
				"  %4d "//themp
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->cpu_freq.cpufreq_list[5], config->cpu_load[5].busy, config->cpu_load[5].iowait,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C5:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"  %4d "//themp
				"  %4d "//thempB
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"%5d %3d%%%3d%%\t"//CPU4
				"  %4d "//themp
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->cpu_freq.cpufreq_list[4], config->cpu_load[4].busy, config->cpu_load[4].iowait,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C4:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"  %4d "//themp
				"  %4d "//thempB
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"%5d %3d%%%3d%%\t"//CPU2
				"%5d %3d%%%3d%%\t"//CPU3
				"  %4d "//themp
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->cpu_freq.cpufreq_list[2], config->cpu_load[2].busy, config->cpu_load[2].iowait,
				config->cpu_freq.cpufreq_list[3], config->cpu_load[3].busy, config->cpu_load[3].iowait,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C2:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"  %4d "//themp
				"  %4d "//thempB
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"%5d %3d%%%3d%%\t"//CPU1
				"  %4d "//themp
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->cpu_freq.cpufreq_list[1], config->cpu_load[1].busy, config->cpu_load[1].iowait,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	case CPU_NR_C1:
		if (cpub_thermal && !cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"  %4d "//themp
				"  %4d "//thempB
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->themp,
				config->thempB,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else if (cpum_thermal) {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"  %4d "//themp
				"  %4d "//thempB
				"  %4d "//thempM
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->themp,
				config->thempB,
				config->thempM,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		} else {
			blen += snprintf((buf + blen), 512,
				"%5d %3d%%%3d%%\t"//CPU0
				"  %4d "//themp
				"  %3d "//gpu_dvfs
				"  %4d "//gpu_temp
				"  %3d "//dram_dvfs
				"  %3d \n",//monitor_cnt
				config->cpu_freq.cpufreq_list[0], config->cpu_load[0].busy, config->cpu_load[0].iowait,
				config->themp,
				config->gpu_dvfs,
				config->gpu_temp,
				config->dram_dvfs,
				monitor_cnt);
		}
		break;
	default:
		printf("err: not support cpu which has %d cores\n", config->max_cpu);
		blen = -1;
		break;
	}
	return blen;
}

