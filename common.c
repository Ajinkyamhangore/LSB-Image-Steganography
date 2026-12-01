/*
File        - common.c
Name        - Ajinkya Ananda Mhangore
Date        - 01-12-2026
Description - Reads bitmap headers and walks through the colour bytes in each row.
              Handles file sizes, extensions and output files for both modes.
*/

#include "common.h"
#include <ctype.h>
#include <errno.h>
#include <string.h>

Status report_error(const char *message)
{
    fprintf(stderr, "Error: %s\n", message);
    return e_failure;
}

FILE *open_input(const char *name)
{
    FILE *file = fopen(name, "rb");
    if (file == NULL)
        perror(name);
    return file;
}

FILE *open_output(const char *name)
{
    FILE *file = fopen(name, "wbx");
    if (file == NULL)
    {
        if (errno == EEXIST)
            fprintf(stderr, "Error: %s already exists. Choose a new output name.\n", name);
        else
            perror(name);
    }
    return file;
}

Status finish_output(FILE *file, const char *name, Status status)
{
    if (fclose(file) != 0)
    {
        perror(name);
        status = e_failure;
    }
    if (status == e_failure && remove(name) != 0)
        perror(name);
    return status;
}

Status get_file_size(FILE *file, uint64_t *size)
{
    if (fseek(file, 0, SEEK_END) != 0)
        return e_failure;
    long end = ftell(file);
    if (end < 0 || fseek(file, 0, SEEK_SET) != 0)
        return e_failure;
    *size = (uint64_t)end;
    return e_success;
}

const char *file_extension(const char *name)
{
    const char *base = name;
    const char *dot = NULL;

    for (const char *p = name; *p != '\0'; ++p)
    {
        if (*p == '/' || *p == '\\')
        {
            base = p + 1;
            dot = NULL;
        }
        else if (*p == '.' && p != base)
            dot = p;
    }
    return dot;
}

int has_bmp_extension(const char *name)
{
    const char *ext = file_extension(name);
    return ext != NULL && strlen(ext) == 4 &&
           tolower((unsigned char)ext[1]) == 'b' &&
           tolower((unsigned char)ext[2]) == 'm' &&
           tolower((unsigned char)ext[3]) == 'p';
}

int valid_extension(const char *extension)
{
    if (extension == NULL || extension[0] != '.' || extension[1] == '\0' ||
        strlen(extension) > MAX_EXTENSION_SIZE)
        return 0;

    for (const char *p = extension + 1; *p != '\0'; ++p)
    {
        if (!isalnum((unsigned char)*p))
            return 0;
    }
    return 1;
}

static uint32_t little_u32(const unsigned char *bytes)
{
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

Status read_bmp_info(FILE *file, BmpStream *image)
{
    unsigned char header[54];
    uint64_t file_size;

    if (get_file_size(file, &file_size) == e_failure ||
        fread(header, 1, sizeof(header), file) != sizeof(header))
        return report_error("Could not read a complete BMP header.");
    if (header[0] != 'B' || header[1] != 'M' || little_u32(header + 14) < 40 ||
        header[26] != 1 || header[27] != 0 || header[28] != 24 || header[29] != 0 ||
        little_u32(header + 30) != 0)
        return report_error("Use an uncompressed 24-bit BMP image.");

    uint32_t offset = little_u32(header + 10);
    uint32_t width = little_u32(header + 18);
    uint32_t height = little_u32(header + 22);
    if (width == 0 || width > INT32_MAX || height == 0 ||
        offset < 14ULL + little_u32(header + 14))
        return report_error("The BMP dimensions or pixel offset are invalid.");

    uint32_t rows = height > INT32_MAX ? 0U - height : height;
    uint64_t row_bytes = (uint64_t)width * 3;
    unsigned int padding = (unsigned int)((4 - row_bytes % 4) % 4);
    uint64_t pixel_end = offset + (row_bytes + padding) * rows;
    uint32_t declared_size = little_u32(header + 2);
    if (pixel_end > file_size ||
        (declared_size != 0 && (declared_size < pixel_end || declared_size > file_size)))
        return report_error("The BMP size does not match its pixel data.");

    image->input = file;
    image->output = NULL;
    image->pixel_offset = offset;
    image->row_bytes = row_bytes;
    image->row_left = row_bytes;
    image->remaining = row_bytes * rows;
    image->padding = padding;
    return e_success;
}

Status copy_bmp_header(BmpStream *image)
{
    unsigned char buffer[4096];
    uint32_t left = image->pixel_offset;
    if (fseek(image->input, 0, SEEK_SET) != 0)
        return e_failure;

    while (left > 0)
    {
        size_t count = left < sizeof(buffer) ? left : sizeof(buffer);
        if (fread(buffer, 1, count, image->input) != count ||
            fwrite(buffer, 1, count, image->output) != count)
            return e_failure;
        left -= (uint32_t)count;
    }
    return e_success;
}

int read_pixel_byte(BmpStream *image)
{
    if (image->remaining == 0)
        return EOF;
    if (image->row_left == 0)
    {
        for (unsigned int i = 0; i < image->padding; ++i)
        {
            int byte = fgetc(image->input);
            if (byte == EOF || (image->output != NULL && fputc(byte, image->output) == EOF))
                return EOF;
        }
        image->row_left = image->row_bytes;
    }
    --image->row_left;
    --image->remaining;
    return fgetc(image->input);
}

Status copy_remaining_img_data(FILE *source, FILE *destination)
{
    unsigned char buffer[4096];
    size_t count;

    while ((count = fread(buffer, 1, sizeof(buffer), source)) != 0)
    {
        if (fwrite(buffer, 1, count, destination) != count)
            return e_failure;
    }
    return ferror(source) ? e_failure : e_success;
}
