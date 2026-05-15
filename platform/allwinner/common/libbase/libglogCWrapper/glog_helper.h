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
#pragma once

#include <glog/logging.h>
#include <glog/raw_logging.h>

//配置输出日志的目录：
#define GLOG_FILE_PATH "/tmp/log"


class GLogHelper
{
public:
    class GLogConfig
    {
    public:
        std::string program;
        //"log messages go to stderr instead of logfiles"
        bool FLAGS_logtostderr;
        //"color messages logged to stderr (if supported by terminal)"
        bool FLAGS_colorlogtostderr;
        //"log messages at or above this level are copied to stderr in addition to logfiles.  This flag obsoletes --alsologtostderr."
        int FLAGS_stderrthreshold;
        //"Messages logged at a lower level than this don't actually get logged anywhere"
        int FLAGS_minloglevel;
        //"Buffer log messages logged at this level or lower (-1 means don't buffer; 0 means buffer INFO only;...)"
        int FLAGS_logbuflevel;
        //"Buffer log messages for at most this many seconds"
        int FLAGS_logbufsecs;
        //"Log file mode/permissions."
        int FLAGS_logfile_mode;
        //"approx. maximum log file size (in MB). A value of 0 will be silently overridden to 1."
        int FLAGS_max_log_size;
        //"Stop attempting to log to disk if the disk is full."
        bool FLAGS_stop_logging_if_full_disk;
        //"Show all VLOG(m) messages for m <= this. Overridable by --vmodule."
        int FLAGS_v;

        // e.g., filename prefix is "/tmp/log/LOG-SDV-"
        std::string LogDir; //e.g., "/tmp/log"
        std::string InfoLogFileNameBase;  //e.g., "LOG-"
        std::string LogFileNameExtension;    //e.g., "SDV-"

        GLogConfig();
        ~GLogConfig();
    };
    //GLOG配置：
    //GLogHelper(const char* program);
    GLogHelper(GLogConfig& config);

    //GLOG内存清理：
    ~GLogHelper();
};
