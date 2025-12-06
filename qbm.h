#ifndef QBM_H
#define QBM_H

#include "stdio.h"
#include "stdint.h"

/*

QBM file format :
Header :
“QB” : 2 Bytes
Image size : 4 Bytes (File size - 12 Bytes of header)
Color Format : 1 Byte (Grayscale, RGB …)
Precision : 1 Byte
Width : 2 Bytes
Height : 2 Bytes
Actual data :
0xf7 0xc7 0x1e 0x90 0xf9 0x95 0x10 0x13 0xce 0xc6 …

*/

typedef struct qbm_header
{
    char Signature[3];
    uint32_t Image_size;
    uint8_t Color_format;
    uint8_t Precision;
    uint16_t Width;
    uint16_t Height;
} qbm_header;

typedef struct qbm_file
{
    qbm_header header;
    uint8_t* Image_data;
} qbm_file;

typedef enum
{
    Gray = 0x01,
    RGB  = 0x02,
} qbm_color_fmt;

int write_qbm_file(const char* filename, uint32_t Image_size, uint8_t Color_format, 
    uint8_t Precision, uint16_t Width, uint16_t Height, uint8_t* Image_data);

int read_qbm_file(const char* filename, qbm_file *Image_file);

void print_image_info(qbm_header header);

#endif