/*
File        - encode.c
Name        - Ajinkya Ananda Mhangore
Date        - 01-12-2026
Description - Hides a signature, a file extension, a size and a message in a bitmap.
              Copies the rest of the picture to the new image file.
*/

#include "encode.h"
#include <inttypes.h>
#include <string.h>

static Status encode_byte_to_lsb(unsigned char data, BmpStream *image)
{
    for (int shift = 7; shift >= 0; --shift)
    {
        int colour = read_pixel_byte(image);
        if (colour == EOF)
            return e_failure;
        int bit = (data >> shift) & 1;
        int new_colour = (colour & 0xFE) | bit;
        if (fputc(new_colour, image->output) == EOF)
            return e_failure;
    }
    return e_success;
}

static Status encode_text(const char *text, BmpStream *image)
{
    for (const char *p = text; *p != '\0'; ++p)
    {
        if (encode_byte_to_lsb((unsigned char)*p, image) == e_failure)
            return e_failure;
    }
    return e_success;
}

static Status encode_size(uint32_t size, BmpStream *image)
{
    for (int shift = 24; shift >= 0; shift -= 8)
    {
        if (encode_byte_to_lsb((unsigned char)(size >> shift), image) == e_failure)
            return e_failure;
    }
    return e_success;
}

static Status check_capacity(EncodeInfo *info, const char *signature)
{
    uint64_t secret_size;
    if (get_file_size(info->secret, &secret_size) == e_failure)
        return report_error("Could not measure the secret file.");
    if (secret_size == 0)
        return report_error("The secret file is empty.");
    if (secret_size > UINT32_MAX)
        return report_error("The secret file exceeds the 32-bit size field.");

    const char *marker = signature == NULL ? MAGIC_STRING : signature;
    size_t marker_size = strlen(marker);
    if (marker_size > UINT32_MAX)
        return report_error("The custom signature is too long.");

    uint64_t overhead = 8ULL + marker_size + strlen(info->extension);
    if (signature != NULL)
        overhead += 4;
    uint64_t available = info->image.remaining / 8;
    if (overhead + secret_size > available)
    {
        fprintf(stderr, "Error: Image too small. Need %" PRIu64
                " hidden bytes including metadata, have %" PRIu64 ".\n",
                overhead + secret_size, available);
        return e_failure;
    }
    info->secret_size = (uint32_t)secret_size;
    return e_success;
}

static Status encode_contents(EncodeInfo *info, const char *signature)
{
    BmpStream *image = &info->image;
    const char *marker = signature == NULL ? MAGIC_STRING : signature;

    puts("Copying the BMP header.");
    if (copy_bmp_header(image) == e_failure)
        return report_error("Could not copy the BMP header.");

    puts("Encoding the signature.");
    if (signature != NULL && encode_size((uint32_t)strlen(marker), image) == e_failure)
        return report_error("Could not write the signature length.");
    if (encode_text(marker, image) == e_failure)
        return report_error("Could not write the signature.");

    puts("Encoding the secret file extension and size.");
    if (encode_size((uint32_t)strlen(info->extension), image) == e_failure ||
        encode_text(info->extension, image) == e_failure ||
        encode_size(info->secret_size, image) == e_failure)
        return report_error("Could not write the file information.");

    puts("Encoding the file data.");
    for (uint32_t i = 0; i < info->secret_size; ++i)
    {
        int byte = fgetc(info->secret);
        if (byte == EOF || encode_byte_to_lsb((unsigned char)byte, image) == e_failure)
            return report_error("Could not encode all the secret bytes.");
    }
    if (fgetc(info->secret) != EOF || ferror(info->secret))
        return report_error("The secret file changed or could not be read.");

    puts("Copying the rest of the image.");
    if (copy_remaining_img_data(image->input, image->output) == e_failure)
        return report_error("Could not finish copying the image.");
    return e_success;
}

Status do_encoding(const Options *options)
{
    EncodeInfo info = {0};
    const char *output = options->output_name == NULL ? "steged_img.bmp" : options->output_name;
    info.extension = file_extension(options->secret_name);

    if (!has_bmp_extension(output))
        return report_error("Give the output image a .bmp extension.");
    if (!valid_extension(info.extension))
        return report_error("Use a secret file with a dot and 1 to 15 letters or digits after it.");

    FILE *cover = open_input(options->image_name);
    if (cover == NULL)
        return e_failure;
    Status status = read_bmp_info(cover, &info.image);
    if (status == e_success)
    {
        info.secret = open_input(options->secret_name);
        status = info.secret == NULL ? e_failure : check_capacity(&info, options->signature);
    }
    if (status == e_success)
    {
        info.image.output = open_output(output);
        if (info.image.output == NULL)
            status = e_failure;
        else
        {
            status = encode_contents(&info, options->signature);
            status = finish_output(info.image.output, output, status);
        }
    }

    if (info.secret != NULL)
        fclose(info.secret);
    fclose(cover);
    if (status == e_success)
        printf("Encoded %" PRIu32 " bytes into %s\n", info.secret_size, output);
    return status;
}
