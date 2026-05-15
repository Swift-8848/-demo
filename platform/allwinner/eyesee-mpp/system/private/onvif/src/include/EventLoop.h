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
 * EventLoop.h
 *
 *  Created on: 2017年1月17日
 *      Author: liu
 */

#ifndef SRC_EVENTLOOP_H_
#define SRC_EVENTLOOP_H_

#include <sys/epoll.h>
#include <vector>

#define MAX_EVENTS 1024

namespace onvif {

class EventLoopHandler {
public:
    virtual ~EventLoopHandler() {};
    virtual void onRead(int fd) {};
    virtual void onWrite(int fd) {};
    virtual void onError(int fd) {};
    virtual const char* info() = 0;
};

class EventLoop {
public:
    typedef void(BeforeReclaFunc)(int fd, EventLoopHandler *handler);

    enum EventType {
        EventTypeRead,
        EventTypeWrite,
        EventTypeError
    };

    EventLoop();
    ~EventLoop();

    int scheduleEvent(int fd, EventType type, EventLoopHandler *handler);
    int scheduleEvent(int fd, EventType type, EventLoopHandler *handler, int timeout);
    int unscheduleEvent(int fd);
    int registBeforeReclaFunc(int fd, BeforeReclaFunc *func);
    void run();
    void stop();

private:
    struct CallbackData;
    bool validCallbackData(CallbackData *cb);
    void releaseCallbackData(CallbackData *cb);
    int initEventFd();

private:
    struct CallbackData {
        int fd;
        int countDown;
        EventLoopHandler *handler;
        BeforeReclaFunc *beforeReclaFunc;
    };

    typedef std::vector<CallbackData*> CallbackDataList;

    int createEpoll();
    void oneStep();

    bool _isRuning;
    int _epollFd;
    int _eventFd;
    struct epoll_event _events[MAX_EVENTS];
    CallbackDataList _callbackList;
};

} /* namespace onvif */

#endif /* SRC_EVENTLOOP_H_ */
