/*
 * Copyright (c) 2008-2038 Allwinner Technology Co. Ltd.
 * All rights reserved.
 *
 * File : imagedecodedemo.c
 * Description : images soft decode test
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <ctype.h>
#include "png_decode.h"
#include "jpg_decode.h"
#include "bmp_decode.h"


static void show_help(void)
{
    printf("***********************************************************\n");
    printf(" please enter following instructoins!\n");
    printf(" support formats:png,jpg,bmp,gif\n");
    printf(" imagedecodedemo argv[1] argv[2] argv[3] argv[4]\n");
    printf(" argv[1]: input data path\n");
    printf(" argv[2]: out data path\n");
    printf(" argv[3]: picture width\n");
    printf(" argv[4]: picture height\n");
    printf("***********************************************************\n");
    printf("usage:\n");
    printf("1.png decode:imagedecodedemo /mnt/UDISK/1920x1080.png /mnt/UDISK/pngout.rgb 1920 1080\n");
    printf("2.jpg decode:imagedecodedemo /mnt/UDISK/1920x1080.jpg /mnt/UDISK/jpgout.rgb 1920 1080\n");
    printf("3.gif decode:imagedecodedemo /mnt/UDISK/1920x1080.gif /mnt/UDISK/gifout.rgb 1920 1080\n");
    printf("4.bmp decode:imagedecodedemo /mnt/UDISK/1920x1080.bmp /mnt/UDISK/bmpout.rgb 1920 1080\n");
    printf("***********************************************************\n");
}

static int is_jpeg(char const *filename)
{
        char *buff = strrchr(filename, '.');

        if (strcasecmp((buff + 1), "JPG") == 0 || strcasecmp((buff + 1), "jpg") == 0) {
                return 1;
	}
        else
        {
                return 0;
        }
}

static int is_gif(char const *filename)
{
        char *buff = strrchr(filename, '.');

        if (strcasecmp((buff + 1), "GIF") == 0 || strcasecmp((buff + 1), "gif") == 0 ) {
                return 1;
        } else {
                return 0;
        }
}

static int is_png(char const *filename)
{
        char *buff = strrchr(filename, '.');

        if (strcasecmp((buff + 1), "PNG") == 0 || strcasecmp((buff + 1), "png") == 0 ) {
               return 1;
        } else {
               return 0;
        }
}

static int is_bmp(char const *filename)
{
        char *buff = strrchr(filename, '.');

        if (strcasecmp((buff + 1), "BMP") == 0 || strcasecmp((buff + 1), "bmp") == 0 ) {
               return 1;
        } else {
               return 0;
        }
}


int main(int argc, char **argv)
{
    char pInputFile[128];
    char pOutputFile[128];
    int inWidth, inHeight, outWidth, outHeight, inComp, outComp;
    unsigned char *rgb_data = NULL;
    int rgb_size;
    int ret;
    FILE *rgbfile;

    if(argc != 5){
        show_help();
        return -1;
    }

    memset(pInputFile, 0, sizeof(pInputFile));
    memset(pOutputFile, 0, sizeof(pOutputFile));
    snprintf(pInputFile, sizeof(pInputFile), "%s", argv[1]);
    snprintf(pOutputFile, sizeof(pOutputFile), "%s", argv[2]);
    inWidth = atoi(argv[3]);
    inHeight = atoi(argv[4]);
    inComp = 4;

    rgb_data = (unsigned char *)malloc(inWidth*inHeight*inComp);

    if (rgb_data == NULL)
    {
        printf("malloc rgb_data fail\n");
        return -1;
    }

    if(is_png(pInputFile))
    {
        printf("INFO:go to decode png\n");

        ret = png_decode(pInputFile, rgb_data, &outWidth, &outHeight, &outComp);

        if(ret < 0)
        {
            printf("png decode fail\n");
            free(rgb_data);
            return -1;
        }
    }
    else if(is_jpeg(pInputFile))
    {
        printf("INFO:go to decode jpg\n");

        ret = jpg_decode_sw(pInputFile, rgb_data, &outWidth, &outHeight, &outComp);

        if(ret < 0)
        {
            printf("jpg decode fail\n");
            free(rgb_data);
            return -1;
        }
    }
    else if(is_bmp(pInputFile))
    {
        printf("INFO:go to decode bmp\n");

        ret = bmp_decode_sw(pInputFile, rgb_data, &outWidth, &outHeight, &outComp);

        if(ret < 0)
        {
            printf("bmp decode fail\n");
            free(rgb_data);
            return -1;
        }
    }
    else if(is_gif(pInputFile))
    {
        printf("INFO:go to decode gif\n");

        ret = gif_decode_sw(pInputFile, rgb_data, &outWidth, &outHeight, &outComp);

        if(ret < 0)
        {
            printf("gif decode fail\n");
            free(rgb_data);
            return -1;
        }
    }
    else
    {
        printf("not support, please check formats\n");
        show_help();
        free(rgb_data);
        return -1;
    }

    rgb_size = outWidth * outHeight * outComp;

    printf("images decode , outWidth = %d, outHeight = %d, outComp = %d\n", outWidth, outHeight, outComp);

    rgbfile = fopen(pOutputFile, "wb");

    fwrite(rgb_data, rgb_size, 1, rgbfile);

    fclose(rgbfile);

    free(rgb_data);

    return 0;
}
