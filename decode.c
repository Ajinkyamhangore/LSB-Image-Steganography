/*
File        - decode.c
Name        - Ajinkya Ananda Mhangore
Date        - 01-12-2026
Description - Reads the hidden bits and checks the signature and stored sizes.
              Rebuilds the message and saves it under the chosen output name.
*/

#include "decode.h"
#include "common.h"
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>

static Status decode_byte_from_lsb(BmpStream *image, unsigned char *data)
{
    unsigned int value = 0;
    for (int bit = 0; bit < 8; ++bit)
    {
        int colour = read_pixel_byte(image);
        if (colour == EOF)
            return e_failure;
        value = (value << 1) | ((unsigned int)colour & 1U);
    }
    *data = (unsigned char)value;
    return e_success;
}

static Status decode_size(BmpStream *image, uint32_t *size)
{
    uint32_t value = 0;
    for (int i = 0; i < 4; ++i)
    {
        unsigned char byte;
        if (decode_byte_from_lsb(image, &byte) == e_failure)
            return e_failure;
        value = (value << 8) | byte;
    }
    *size = value;
    return e_success;
}

static Status check_signature(BmpStream *image, const char *signature)
{
    const char *marker = signature == NULL ? MAGIC_STRING : signature;
    if (signature != NULL)
    {
        uint32_t stored_length;
        if (decode_size(image, &stored_length) == e_failure ||
            stored_length != strlen(marker) || stored_length > image->remaining / 8)
            return e_failure;
    }

    for (const char *p = marker; *p != '\0'; ++p)
    {
        unsigned char byte;
        if (decode_byte_from_lsb(image, &byte) == e_failure || byte != (unsigned char)*p)
            return e_failure;
    }
    return e_success;
}

static Status decode_metadata(BmpStream *image, const char *signature,
                              char extension[], uint32_t *secret_size)
{
    uint32_t length;
    if (fseek(image->input, (long)image->pixel_offset, SEEK_SET) != 0)
        return report_error("Could not reach the BMP pixels.");
    puts("Checking the signature.");
    if (check_signature(image, signature) == e_failure)
        return report_error("Signature mismatch. Check the image and the -p marker.");

    puts("Reading the original extension and size.");
    if (decode_size(image, &length) == e_failure || length < 2 || length > MAX_EXTENSION_SIZE)
        return report_error("The stored extension length is invalid.");
    for (uint32_t i = 0; i < length; ++i)
    {
        unsigned char byte;
        if (decode_byte_from_lsb(image, &byte) == e_failure || byte == 0 || byte > 127)
            return report_error("Could not read a valid file extension.");
        extension[i] = (char)byte;
    }
    extension[length] = '\0';
    if (!valid_extension(extension))
        return report_error("The stored extension is invalid.");
    if (decode_size(image, secret_size) == e_failure || *secret_size == 0 ||
        *secret_size > image->remaining / 8)
        return report_error("The stored file size is invalid for this image.");
    return e_success;
}

static char *make_output_name(const char *requested, const char *extension)
{
    const char *name = requested == NULL ? "decoded" : requested;
    const char *suffix = file_extension(name) == NULL ? extension : "";
    size_t name_length = strlen(name);
    size_t suffix_length = strlen(suffix);
    if (name_length > SIZE_MAX - suffix_length - 1)
        return NULL;
    char *result = malloc(name_length + suffix_length + 1);
    if (result != NULL)
    {
        memcpy(result, name, name_length);
        memcpy(result + name_length, suffix, suffix_length + 1);
    }
    return result;
}

static Status recover_file(BmpStream *image, uint32_t size, const char *name)
{
    FILE *file = open_output(name);
    if (file == NULL)
        return e_failure;

    Status status = e_success;
    for (uint32_t i = 0; i < size; ++i)
    {
        unsigned char byte;
        if (decode_byte_from_lsb(image, &byte) == e_failure || fputc(byte, file) == EOF)
        {
            status = report_error("Could not recover all the secret bytes.");
            break;
        }
    }
    status = finish_output(file, name, status);
    if (status == e_success)
        printf("Decoded %" PRIu32 " bytes into %s\n", size, name);
    return status;
}

Status do_decoding(const Options *options)
{
    FILE *cover = open_input(options->image_name);
    if (cover == NULL)
        return e_failure;

    BmpStream image;
    char extension[MAX_EXTENSION_SIZE + 1];
    uint32_t secret_size;
    Status status = read_bmp_info(cover, &image);
    if (status == e_success)
        status = decode_metadata(&image, options->signature, extension, &secret_size);
    if (status == e_success)
    {
        char *name = make_output_name(options->output_name, extension);
        if (name == NULL)
            status = report_error("Could not allocate space for the output name.");
        else
        {
            status = recover_file(&image, secret_size, name);
            free(name);
        }
    }
    fclose(cover);
    return status;
}
