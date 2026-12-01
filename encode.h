/*
File        - encode.h
Name        - Ajinkya Ananda Mhangore
Date        - 01-12-2026
Description - Defines the information needed to hide a file in a bitmap.
              Declares the function that starts the encoding process.
*/

#ifndef ENCODE_H
#define ENCODE_H

#include "common.h"

typedef struct
{
    BmpStream image;
    FILE *secret;
    const char *extension;
    uint32_t secret_size;
} EncodeInfo;

Status do_encoding(const Options *options);

#endif
