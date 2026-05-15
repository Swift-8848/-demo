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
 * CameraV4l2.h
 *
 *  Created on: 2016年6月30日
 *      Author: A
 */

#ifndef LIVE_IPCPROGRAM_CAMERAV4L2_H_
#define LIVE_IPCPROGRAM_CAMERAV4L2_H_

#include <string>

using namespace std;

namespace BYL {

class CameraV4l2 {
public:
	CameraV4l2();
	virtual ~CameraV4l2();
	int openDevice(string const &name);
	void setCaptureSize(int width, int height);
	void setCaptureFormat(unsigned int type);
	int getCaptureData(unsigned char *&data, int &size);
	int freeCaptureData(unsigned char *&data);
	int read_frame(unsigned char *dest, int &size);
	int saveFrameData(string const &fileName);
	int closeDevice();

private:
	unsigned int _captureWidth;
	unsigned int _captureHeight;
	int _cameraFd;
	unsigned int _captureFormat;
	struct FrameBuffer; //forward
	FrameBuffer *_frameBufferArray;
	unsigned int _bufferTotal;


	struct FrameBuffer {
		unsigned char *start;
		int length;
	};

	int configureCamera();
	int init_camera_device();
	int init_mmap();
	int start_capturing();
	void stop_capturing();
};

} /* namespace BYL */

#endif /* LIVE_IPCPROGRAM_CAMERAV4L2_H_ */
