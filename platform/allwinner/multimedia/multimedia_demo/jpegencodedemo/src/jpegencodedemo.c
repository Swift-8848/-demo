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
#include <jpeglib.h>


static void show_help(void)
{
    printf("***********************************************************\n");
    printf(" please enter following instructoins!\n");
    printf(" jpegencodedemo argv[1] argv[2] argv[3] argv[4]\n");
    printf(" argv[1]: input data path\n");
    printf(" argv[2]: out data path\n");
    printf(" argv[3]: picture width\n");
    printf(" argv[4]: picture height\n");
    printf("***********************************************************\n");
    printf("usage:\n");
    printf("jpegencodedemo /mnt/UDISK/jpgout.rgb /mnt/UDISK/1920x1080.jpg 1920 1080\n");
    printf("***********************************************************\n");
}

void write_jpeg_file(const char *filename, unsigned char *image_data, int width, int height) {
    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;
    FILE *outfile;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);

    if ((outfile = fopen(filename, "wb")) == NULL) {
        fprintf(stderr, "open file fail %s\n", filename);
        exit(1);
    }

    jpeg_stdio_dest(&cinfo, outfile);

    cinfo.image_width = width;
    cinfo.image_height = height;
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;

    jpeg_set_defaults(&cinfo);
    jpeg_set_quality(&cinfo, 90, TRUE); //[0,100]

    jpeg_start_compress(&cinfo, TRUE);

    while (cinfo.next_scanline < cinfo.image_height) {
        JSAMPROW row_pointer[1];
        row_pointer[0] = &image_data[cinfo.next_scanline * width * 3];
        jpeg_write_scanlines(&cinfo, row_pointer, 1);
    }

    jpeg_finish_compress(&cinfo);
    fclose(outfile);

    jpeg_destroy_compress(&cinfo);
}

int main(int argc, char **argv)
{
    char pInputFile[128];
    char pOutputFile[128];
    int  jpgWidth, jpgHeight, inComp, outComp;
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
    jpgWidth = atoi(argv[3]);
    jpgHeight = atoi(argv[4]);
    inComp = 3;

    printf("jpg encode , outWidth = %d, outHeight = %d\n", jpgWidth, jpgHeight);

    rgbfile = fopen(pInputFile, "rb");

    if(!rgbfile)
    {
	printf("open file error\n");
	return -1;
    }


    fseek(rgbfile, 0, SEEK_END);
    rgb_size = ftell(rgbfile);
    fseek(rgbfile, 0, SEEK_SET);

    printf("rgb_size:%d\n", rgb_size);


    rgb_data = (unsigned char *)malloc(rgb_size);

    if (rgb_data == NULL)
    {
        printf("malloc rgb_data fail\n");
	fclose(rgbfile);
        return -1;
    }

    int read_size = fread(rgb_data, 1, rgb_size, rgbfile);

    if(read_size != rgb_size)
    {
        printf("read error\n");
	fclose(rgbfile);
        free(rgb_data);
        return -1;
    }

    write_jpeg_file(pOutputFile, rgb_data, jpgWidth, jpgHeight);

    fclose(rgbfile);

    free(rgb_data);

    printf("save file:%s success!\n", pOutputFile);
    return 0;
}
