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
 * template_helper.h
 *
 *  Created on: 2017年11月9日
 *      Author: liuyangcheng
 */

#ifndef CUSTOM_AW_APPS_NEWIPC_SOURCE_COMMON_TEMPLATE_HELPER_H_
#define CUSTOM_AW_APPS_NEWIPC_SOURCE_COMMON_TEMPLATE_HELPER_H_

#include <stdio.h>
#include <iostream>
#include <vector>
#include <memory>
#include <string.h>

#define varName(x) (#x)
#define MAX_CONST_CHAR 25
#define H_MIN(a, b) (a)<(b)?(a):(b)
#define _T(s) \
    getChr(s,0), \
    getChr(s,1), \
    getChr(s,2), \
    getChr(s,3), \
    getChr(s,4), \
    getChr(s,5), \
    getChr(s,6), \
    getChr(s,7), \
    getChr(s,8), \
    getChr(s,9), \
    getChr(s,10), \
    getChr(s,11), \
    getChr(s,12), \
    getChr(s,13), \
    getChr(s,14), \
    getChr(s,15), \
    getChr(s,16), \
    getChr(s,17), \
    getChr(s,18), \
    getChr(s,19), \
    getChr(s,20), \
    getChr(s,21), \
    getChr(s,22), \
    getChr(s,23), \
    getChr(s,24), \
    getChr(s,25)

#define getChr(name, ii) ((H_MIN(ii, MAX_CONST_CHAR)) < strlen(name)?name[ii]:0)

#define IObserverWrap(type) EyeseeLinux::IObserver_d<_T(varName(type))>

#define AsyncObserverWrap(type) AsyncObserver<_T(varName(type))>

#define ISubjectWrap(type) EyeseeLinux::ISubject_d<_T(varName(type))>

#endif /* CUSTOM_AW_APPS_NEWIPC_SOURCE_COMMON_TEMPLATE_HELPER_H_ */
