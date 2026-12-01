/*
File        - common.h
Name        - Ajinkya Ananda Mhangore
Date        - 01-12-2026
Description - Declares the bitmap reader and settings shared by both modes.
              Lists the file and pixel helpers used throughout the project.
*/

#ifndef COMMON_H
#define COMMON_H

#include <stdint.h>
#include <stdio.h>
#include "types.h"

#define MAGIC_STRING "#*"
#define MAX_EXTENSION_SIZE 16

typedef struct
{
    FILE *input;
    FILE *output;
    uint32_t pixel_offset;
    uint64_t row_bytes;
    uint64_t row_left;
    uint64_t remaining;
    unsigned int padding;
} BmpStream;

Status report_error(const char *message);
FILE *open_input(const char *name);
FILE *open_output(const char *name);
Status finish_output(FILE *file, const char *name, Status status);
Status get_file_size(FILE *file, uint64_t *size);
const char *file_extension(const char *name);
int has_bmp_extension(const char *name);
int valid_extension(const char *extension);
Status read_bmp_info(FILE *file, BmpStream *image);
Status copy_bmp_header(BmpStream *image);
int read_pixel_byte(BmpStream *image);
Status copy_remaining_img_data(FILE *source, FILE *destination);

#endif
