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
 * Converter.h
 *
 *  Created on: 2017年1月4日
 *      Author: liu
 */

#ifndef SRC_XMLBUILDER_H_
#define SRC_XMLBUILDER_H_

#include <string>
#include <vector>
#include <map>

class TiXmlElement;
class TiXmlNode;

namespace onvif {

class XmlBuilder {
public:
    typedef std::vector<XmlBuilder*> XmlBuilderList;
    typedef std::map<std::string, std::string> AttribList;
    typedef std::map<std::string, std::string> NamespaceMap;

public:
    XmlBuilder();
    XmlBuilder(const std::string &tag);
    XmlBuilder(const XmlBuilder &obj, const std::string &tag);
    XmlBuilder(const std::string &tag, const std::string& value);
    ~XmlBuilder();

    void setPathNamespace(const std::string &name, const std::string &url);
    bool noDefaultNamespace();
    std::string findNamespace(const std::string& key, XmlBuilder &builder);
    std::string findNamespace(const std::string& key);
    std::string& tag();
    std::string& attrib(const std::string& key);

    int intValue();
    std::string& stringValue();

    int parse(const char *str);

    void operator=(int value);
    void operator=(float value);
    void operator=(const char *value);
    void operator=(const std::string &value);
    void operator=(const XmlBuilder &builder);
    void operator=(const bool b);
    XmlBuilder& operator[](const char *path);
    XmlBuilder& getPath(const char *path);

    XmlBuilder& append(XmlBuilder *c);
    void addAttrib(const char *key, const char *value);
    void addAttrib(const char *key, const int value);
    void addAttrib(const char *key, const float value);
    void addAttrib(const std::string &key, const std::string &value);

    int childCount();
    XmlBuilder* getChild(int index);
    bool compareTag(XmlBuilder& node, const std::string& tag);
    bool compareTag(const std::string& tag);

    void dump(int indent = 0);
    const std::string toString();
    const std::string toFormatString();

private:
    std::string parseTag(const std::string &path);
    std::string expandNs(const std::string &tag, XmlBuilder &builder);
    void copyAttrib(XmlBuilder *to, const TiXmlElement *from);
    void elementToBuilder(XmlBuilder *to, const TiXmlElement *from);
    void builderToElement(bool isRoot, TiXmlElement *to, XmlBuilder *from);

private:
    std::string _tag;
    std::string _value;
    AttribList _attrib;

    const XmlBuilder *_parent;
    XmlBuilderList _childs;
};

} /* namespace onvif */

#endif /* SRC_XMLBUILDER_H_ */
