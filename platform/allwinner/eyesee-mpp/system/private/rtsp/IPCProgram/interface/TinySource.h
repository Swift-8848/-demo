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
/*
 * TinySource.h
 *
 *  Created on: 2016年8月30日
 *      Author: liu
 */

#ifndef IPCPROGRAM_INTERFACE_TINYSOURCE_H_
#define IPCPROGRAM_INTERFACE_TINYSOURCE_H_

#include "pthread.h"
#include "UsageEnvironment.hh"
#include "FramedSource.hh"
#include <sys/eventfd.h>
#include <stdint.h>
#include <string>

class MediaBufferList;

class TinySource: public FramedSource {
public:
    enum PayloadType {
        PayloadTypeH264, PayloadTypeH265, PayloadTypeAAC
    };

    static TinySource* createNew(UsageEnvironment &env, PayloadType payloadType);
    virtual ~TinySource();

    PayloadType getPayloadType() const;
    void setData(unsigned char*data, unsigned int size, uint64_t pts);
    void setFrameRate(double rate);
    double getFrameRate() const;
    virtual void doGetNextFrame();
    void addRef();
    void minRef();
    void setComment(const std::string &comm);

    void setSps(const std::string &sps) {
        _sps = sps;
    }

    void getSps(std::string &sps) const {
        sps = _sps;
    }

    void setPps(const std::string &pps) {
        _pps = pps;
    }

    void getPps(std::string &pps) const {
        pps = _pps;
    }

    void setVps(const std::string &vps) {
        _vps = vps;
    }

    void getVps(std::string &vps) const {
        vps = _vps;
    }

private:
    TinySource(UsageEnvironment &env, PayloadType type);
    static void doGetNextFrame1(TinySource *source);
    static void eventFdHandler(void* clientData, int mask);
    void clearContext();
    void checkDurationTime();

    double _frameRate;
    PayloadType _type;
    int32_t _refCount;
    uint64_t _lastPts;
    EventTriggerId _eventId;
    struct timeval _lastGetFrameTime;
    int _eventFd;

    MediaBufferList *_list;
    bool _isContinueRun;

    std::string _sps;
    std::string _pps;
    std::string _vps;
};

#endif /* IPCPROGRAM_INTERFACE_TINYSOURCE_H_ */
