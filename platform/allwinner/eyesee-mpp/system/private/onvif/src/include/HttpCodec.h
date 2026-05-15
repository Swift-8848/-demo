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
 * HttpCodec.h
 *
 *  Created on: 2017年1月12日
 *      Author: liu
 */

#ifndef SRC_HTTPCODEC_H_
#define SRC_HTTPCODEC_H_

#include <string>
#include <iostream>

using namespace std;

namespace onvif {

struct HttpRequest {
    string host;
    string method;
    string uri;
    string userAgent;
    string contentType;
    string contentLength;
    string connection;
    string content;

    void dump() {
        cout << "dump the req:" << endl;
        cout << "Method: " << method << endl;
        cout << "Host: " << host << endl;
        cout << "Uri: " << uri << endl;
        cout << "user agent: " << userAgent << endl;
        cout << "content type: " << contentType << endl;
        cout << "content length: " << contentLength << endl;
        cout << "connection: " << connection << endl;
        cout << "content: " << content << endl;
    }
};

struct HttpResponse {
    int statusCode;
    string server;
    string contentType;
    string connection;
    string content;
};


class HttpCodec {
public:
    enum ParseResult {
       ParseFailed,
       ParseContinue,
       ParseSuccess,
    };

    HttpCodec();
    ~HttpCodec();

    static std::string buildMessage(const HttpResponse& resp);
    ParseResult parse(const std::string &str);
    HttpRequest req() {
        return _request;
    };

private:
    static int parseAndFillReq(const std::string &line, bool isContent, HttpRequest& req);

    HttpRequest _request;
};

} /* namespace onvif */

#endif /* SRC_HTTPCODEC_H_ */
