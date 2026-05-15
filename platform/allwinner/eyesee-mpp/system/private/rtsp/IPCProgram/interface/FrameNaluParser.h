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
 * H264FrameParser.h
 *
 *  Created on: 2016年9月24日
 *      Author: liu
 */

#ifndef LIVE_IPCPROGRAM_INTERFACE_H264FRAMEPARSER_H_
#define LIVE_IPCPROGRAM_INTERFACE_H264FRAMEPARSER_H_

#include <stdint.h>
#include <vector>

namespace Byl {

class FrameNaluParser {
  public:
    enum H264FrameParserType { ManagerBuffer, NotManagerBuffer };

    FrameNaluParser(H264FrameParserType type);
    FrameNaluParser(uint8_t *buffer, int32_t size);
    ~FrameNaluParser();

    void setBuffer(uint8_t *buffer, uint32_t size);
    void resetParser();
    // note: 先调用findNalu判断有没有，再使用getNextNaluBuffer去读取
    bool findNalu();
    bool getNextNaluBuffer(uint8_t *&buffer, uint32_t &size, bool &isLastNalu);
    void dumpStartcode();

  private:
    bool findStartcode(uint8_t *start, uint8_t *end, uint8_t *&startcode, uint32_t &startcodeSize);

  private:
    H264FrameParserType _type;
    uint8_t *_buffer;
    uint32_t _bufferSize;
    uint8_t *_currStartPtr;
    uint8_t *_nextStartPtr;
    uint32_t _currStartcodeSize;
    uint32_t _nextStartcodeSize;
    bool _isLastNalu;
    std::vector<uint8_t *> startcodeOffsets;
};

} /* namespace Byl */

#endif /* LIVE_IPCPROGRAM_INTERFACE_H264FRAMEPARSER_H_ */
