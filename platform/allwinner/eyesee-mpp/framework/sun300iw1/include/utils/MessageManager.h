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
#ifndef _MESSAGEMANAGER_H_
#define _MESSAGEMANAGER_H_

#include <vector>
#include <list>
#include <condition_variable>

namespace EyeseeLinux {

class BaseMsgContent
{
public:
    virtual ~BaseMsgContent();
};

class SmartMessage
{
public:
    /**
      User-defined message code so that the recipient can identify 
      what this message is about.
    */
    int what;
    std::vector<int> args;
    std::shared_ptr<BaseMsgContent> spData;
    class MessageReply
    {
    public:
        int mnReplyResult;
        BaseMsgContent *mpReplyData; //derived class type is based on what.

        void NotifyOne();
        int WaitReply(int nTimeout); //unit:ms
        MessageReply();
        ~MessageReply();
    private:
        /**
          @param mReplyMutex, mReplyCV, mnReplySemValue
            these params are used to implement semaphore.
        */
        std::mutex mReplyMutex;
        std::condition_variable mReplyCV;
        int mnReplySemValue;
    };
    std::shared_ptr<MessageReply> spMsgReply;

    int Reset();

    SmartMessage& operator=(const SmartMessage& lRef); //copy assignment
    SmartMessage& operator=(SmartMessage&& rRef); //move assignment, param rRef can't be const, because we will change rRef's member.
    SmartMessage();
    SmartMessage(const SmartMessage& lRef); //copy constructor
    SmartMessage(SmartMessage&& rRef); //move constructor
    ~SmartMessage();
};

class MessageManager
{
public:
    int PutMessage(const SmartMessage& MsgIn);
    int GetMessage(SmartMessage& MsgOut);   //return value is NOT_ENOUGH_DATA, UNKNOWN_ERROR, NO_ERROR
    int WaitMessage(unsigned int timeout = 0);  //return value is the message number.
    void ClearMessageList();
    int GetMessageCount();
    MessageManager(int nMsgCount=8);
    ~MessageManager();
private:
    std::mutex mLock;
    std::condition_variable mcvMsgListChanged;
    bool mWaitMsgFlag;
    int mCount; //total message count, including idle and valid.
    std::list<SmartMessage>  mValidMsgList;
    std::list<SmartMessage>  mIdleMsgList;
};

}
#endif  /* _MESSAGEMANAGER_H_ */

