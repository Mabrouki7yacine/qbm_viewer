#include "qbm.h"
#include <fcntl.h>
#include <stdio.h>  
#include <string.h> 
#include <unistd.h> 
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <stdlib.h>

int write_qbm_file(const char* filename,
                   uint32_t Image_size, uint8_t Color_format,
                   uint8_t Precision, uint16_t Width, uint16_t Height,
                   uint8_t* Image_data)
{
    FILE* fp = fopen(filename, "wb"); // create/truncate
    if (!fp) {
        fprintf(stderr, "write_qbm_file: fopen('%s','wb') failed: ", filename);
        perror(NULL);
        return -1;
    }

    // Signature "QB"
    char sig[2] = {'Q','B'};
    if (fwrite(sig, 1, 2, fp) != 2) { perror("fwrite sig"); fclose(fp); return -1; }

    uint8_t u32[4] = {
        (uint8_t)(Image_size & 0xFF),
        (uint8_t)((Image_size >> 8) & 0xFF),
        (uint8_t)((Image_size >> 16) & 0xFF),
        (uint8_t)((Image_size >> 24) & 0xFF)
    };
    if (fwrite(u32, 1, 4, fp) != 4) { perror("fwrite Image_size"); fclose(fp); return -1; }

    if (fwrite(&Color_format, 1, 1, fp) != 1) { perror("fwrite Color_format"); fclose(fp); return -1; }
    if (fwrite(&Precision,    1, 1, fp) != 1) { perror("fwrite Precision");    fclose(fp); return -1; }

    uint8_t u16[2];

    u16[0] = (uint8_t)(Width & 0xFF);
    u16[1] = (uint8_t)((Width >> 8) & 0xFF);
    if (fwrite(u16, 1, 2, fp) != 2) { perror("fwrite Width"); fclose(fp); return -1; }

    u16[0] = (uint8_t)(Height & 0xFF);
    u16[1] = (uint8_t)((Height >> 8) & 0xFF);
    if (fwrite(u16, 1, 2, fp) != 2) { perror("fwrite Height"); fclose(fp); return -1; }

    if (Image_size) {
        if (!Image_data) { fprintf(stderr, "write_qbm_file: Image_data NULL with nonzero size\n"); fclose(fp); return -1; }
        if (fwrite(Image_data, sizeof(uint8_t), Image_size, fp) != Image_size) { perror("fwrite Image_data"); fclose(fp); return -1; }
    }

    if (fclose(fp) != 0) { perror("fclose"); return -1; }
    return 0;
}

int read_qbm_file(const char* filename, qbm_file *Image_file)
{
    int fd = open(filename, O_RDONLY);
    if(fd == -1)
    {
        perror("Error opening file");
        close(fd);
        return 1;
    }

    // read fd info especially file size
    struct stat stat_info;
    if((fstat(fd, &stat_info)) == -1)
    {
        perror("Error exec fstat");
        return 1;
    }

    // use mmap to augment performance
    uint8_t* file_in_mem = (uint8_t*) mmap(NULL, stat_info.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (file_in_mem == MAP_FAILED) {
        perror("mmap failed");
        close(fd);
        return 1; 
    }

    // read Signature
    Image_file->header.Signature[0] = file_in_mem[0];
    Image_file->header.Signature[1] = file_in_mem[1];
    Image_file->header.Signature[2] = '\0';

    if(strcmp(Image_file->header.Signature, "QB"))
    {
        printf("Error with Header Signature\n");
        close(fd);
        return 2; 
    }

    // read Image_size
    Image_file->header.Image_size = (file_in_mem[5] << 24) | (file_in_mem[4] << 16) | (file_in_mem[3] << 8) | (file_in_mem[2]);

    // read Color Format
    Image_file->header.Color_format = file_in_mem[6];
    if(Image_file->header.Color_format != (uint8_t) RGB && Image_file->header.Color_format != (uint8_t) Gray)
    {
        printf("Error with Header Color format\n");
        close(fd);
        return 2; 
    }

    // read Precision
    Image_file->header.Precision = file_in_mem[7];
    if(Image_file->header.Precision > 16)
    {
        printf("Error with Header Precision\n");
        close(fd);
        return 2; 
    }

    // read Image_Width
    Image_file->header.Width = (file_in_mem[9] << 8) | (file_in_mem[8]);
    // read Image_Height
    Image_file->header.Height = (file_in_mem[11] << 8) | (file_in_mem[10]);
    uint32_t calc_image_size = (uint32_t) (Image_file->header.Width * Image_file->header.Height);
    if (Image_file->header.Image_size != calc_image_size)
    {
        printf("width, height and Image_size mismatch\n");
        close(fd);
        return 2;
    }

    Image_file->Image_data = (uint8_t*) malloc(Image_file->header.Image_size * sizeof(uint8_t));
    if(Image_file->Image_data == NULL){
        printf("malloc image data failed\n");
        close(fd);
        return 2;
    }

    memcpy(Image_file->Image_data, file_in_mem + 12, Image_file->header.Image_size);
    close(fd);
    return 0;
}


void print_image_info(qbm_header header)
{
    printf("==== QBM File Information ====\n");
    printf("Signature     : %c%c\n", header.Signature[0], header.Signature[1]);
    printf("Image size    : %u bytes\n", header.Image_size);

    printf("Color format  : ");
    switch (header.Color_format) {
        case RGB:
            printf("RGB (0x%02X)\n", header.Color_format);
            break;
        case Gray:
            printf("Grayscale (0x%02X)\n", header.Color_format);
            break;
        default:
            printf("Unknown (0x%02X)\n", header.Color_format);
            break;
    }

    printf("Precision     : %u bits per channel\n", header.Precision);
    printf("Width         : %u pixels\n", header.Width);
    printf("Height        : %u pixels\n", header.Height);
    printf("================================\n");
}
