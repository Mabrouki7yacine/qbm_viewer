#include <stdio.h>
#include <stdlib.h>
#include "qbm.h"
#include "raylib.h"

int main(int argc, char* argv[])
{
    if (argc != 2) {
        printf("Correct Usage : %s filename\n", argv[0]);
        return 1;
    }

    qbm_file image_file = {0};
    printf("filename : %s\n", argv[1]);
    if (read_qbm_file(argv[1], &image_file) != 0) {
        printf("failed read qbm file\n");
        return 1;
    }

    // Choose the right raylib pixel format
    int rlFormat = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE;
    if (image_file.header.Color_format == RGB) {
        rlFormat = PIXELFORMAT_UNCOMPRESSED_R8G8B8;
    } else if (image_file.header.Color_format == Gray) {
        rlFormat = PIXELFORMAT_UNCOMPRESSED_GRAYSCALE;
    } else {
        fprintf(stderr, "Unknown Color_format: 0x%02X\n", image_file.header.Color_format);
        free(image_file.Image_data);
        return 1;
    }


    int w = image_file.header.Width;
    int h = image_file.header.Height;
    if (w <= 0 || h <= 0) {
        fprintf(stderr, "Invalid image dimensions: %dx%d\n", w, h);
        free(image_file.Image_data);
        return 1;
    }

    InitWindow(w, h, "QBM file reader");
    SetTargetFPS(60);

    Image img = {
        .data    = image_file.Image_data,
        .width   = w,
        .height  = h,
        .mipmaps = 1,
        .format  = rlFormat
    };

    Texture2D texture = LoadTextureFromImage(img);

    free(image_file.Image_data);
    image_file.Image_data = NULL;

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawTexture(texture, 0, 0, WHITE);
        EndDrawing();
    }

    UnloadTexture(texture);
    CloseWindow();
    return 0;
}
