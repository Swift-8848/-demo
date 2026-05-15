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
#include <stdio.h>  
#include "g711codec.h"  
  
/* 
 * function: convert PCM audio format to g711 alaw/ulaw.(zqj) 
 *   InAudioData:   PCM data prepared for encoding to g711 alaw/ulaw. 
 *   OutAudioData:  encoded g711 alaw/ulaw. 
 *   DataLen:       PCM data size. 
 *   reserve:       reserved param, no use. 
 */  
  
/*alaw*/  
int PCM2G711a( char *InAudioData, char *OutAudioData, int DataLen, int reserve )  
{     
    //check params.  
    if( (NULL == InAudioData) && (NULL == OutAudioData) && (0 == DataLen) )  
    {  
        printf("Error, empty data or transmit failed, exit !\n");     
        return -1;  
    }  
    
	//printf("DataLen = %d, %s, %d\n", DataLen, __func__, __LINE__);  
	// printf("DataLen = %d, %d\n", DataLen, __LINE__);

    int Retaen = 0;   
    // printf("G711a encode start......\n");
    Retaen = g711a_encode( (unsigned char *)OutAudioData, (short*)InAudioData, DataLen/2 );  
    
	//printf("Retaen = %d, %s, %d\n", Retaen, __func__, __LINE__);  
	// printf("Retaen = %d, %d\n", Retaen, __LINE__);

    return Retaen; //index successfully encoded data len.  
}  
  
/*ulaw*/  
int PCM2G711u( char *InAudioData, char *OutAudioData, int DataLen, int reserve )  
{     
    //check params.  
    if( (NULL == InAudioData) && (NULL == OutAudioData) && (0 == DataLen) )  
    {  
        printf("Error, empty data or transmit failed, exit !\n");     
        return -1;  
    }  
    //printf("DataLen = %d, %s, %d\n", DataLen, __func__, __LINE__);  
  
    int Retuen = 0;   
    // printf("G711u encode start......\n");
    Retuen = g711u_encode( (unsigned char *)OutAudioData, (short*)InAudioData, DataLen/2 );  
    //printf("Retuen = %d, %s, %d\n", Retuen, __func__, __LINE__);  
  
    return Retuen;   
}  
#if 0  
/* 
 * function: convert g711 alaw audio format to PCM.(zqj) 
 *   InAudioData:   g711 alaw data prepared for encoding to PCM. 
 *   OutAudioData:  encoded PCM audio data. 
 *   DataLen:       g711a data size. 
 *   reserve:       reserved param, no use. 
 */  
  
/*alaw*/  
int G711a2PCM( char *InAudioData, char *OutAudioData, int DataLen, int reserve )  
{  
    //check param.  
    if( (NULL == InAudioData) && (NULL == OutAudioData) && (0 == DataLen) )  
    {  
        printf("Error, empty data or transmit failed, exit !\n");     
        return -1;  
    }  
    //printf("DataLen = %d, %s, %d\n", DataLen, __func__, __LINE__);  
  
    int Retade = 0;  
    printf("G711a decode start......\n");  
    Retade = g711a_decode( (short*)OutAudioData, (unsigned char *)InAudioData, DataLen );  
    //printf("Retade = %d, %s, %d\n", Retade, __func__, __LINE__);  
  
    return Retade;  //index successfully decoded data len.  
}  
  
/*ulaw*/  
int G711u2PCM( char *InAudioData, char *OutAudioData, int DataLen, int reserve )  
{  
    //check param.  
    if( (NULL == InAudioData) && (NULL == OutAudioData) && (0 == DataLen) )  
    {  
        printf("Error, empty data or transmit failed, exit !\n");     
        return -1;  
    }  
    //printf("DataLen = %d, %s, %d\n", DataLen, __func__, __LINE__);  
  
    int Retude = 0;  
    printf("G711u decode start......\n");  
    Retude = g711u_decode( (short*)OutAudioData, (unsigned char *)InAudioData, DataLen );  
    //printf("Retude = %d, %s, %d\n", Retude, __func__, __LINE__);  
  
    return Retude;    
}  
#endif
