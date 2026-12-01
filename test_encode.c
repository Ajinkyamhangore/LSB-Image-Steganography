/*
File        - test_encode.c
Name        - Ajinkya Ananda Mhangore
Date        - 01-12-2026
Description - Reads the command line and chooses encoding or decoding.
              Shows the command format when an argument is missing or invalid.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "encode.h"
#include "decode.h"

static void print_usage(FILE *stream, const char *program)
{
    fprintf(stream, "Hide:    %s -e cover.bmp secret.txt [stego.bmp] [-p marker]\n", program);
    fprintf(stream, "Recover: %s -d stego.bmp [output] [-p marker]\n", program);
}

static OperationType check_operation_type(const char *option)
{
    if (strcmp(option, "-e") == 0)
        return e_encode;
    if (strcmp(option, "-d") == 0)
        return e_decode;
    return e_unsupported;
}

static Status read_arguments(int argc, char *argv[], Options *options)
{
    const char *files[3] = {NULL};
    int count = 0;

    if (argc < 3)
        return e_failure;
    options->operation = check_operation_type(argv[1]);
    if (options->operation == e_unsupported)
        return e_failure;

    for (int i = 2; i < argc; ++i)
    {
        if (strcmp(argv[i], "-p") == 0)
        {
            if (options->signature != NULL || i + 1 == argc || argv[i + 1][0] == '\0')
                return e_failure;
            options->signature = argv[++i];
        }
        else
        {
            if (count == 3 || argv[i][0] == '\0' || argv[i][0] == '-')
                return e_failure;
            files[count++] = argv[i];
        }
    }

    int required = options->operation == e_encode ? 2 : 1;
    if (count < required || count > required + 1)
        return e_failure;
    options->image_name = files[0];
    if (options->operation == e_encode)
        options->secret_name = files[1];
    if (count > required)
        options->output_name = files[required];
    return e_success;
}

int main(int argc, char *argv[])
{
    Options options = {0};
    Status status;

    if (argc == 2 && strcmp(argv[1], "--help") == 0)
    {
        print_usage(stdout, argv[0]);
        return EXIT_SUCCESS;
    }
    if (read_arguments(argc, argv, &options) == e_failure)
    {
        print_usage(stderr, argv[0]);
        return EXIT_FAILURE;
    }
    if (!has_bmp_extension(options.image_name))
    {
        report_error("Choose a cover or stego image with a .bmp extension.");
        return EXIT_FAILURE;
    }

    if (options.operation == e_encode)
        status = do_encoding(&options);
    else
        status = do_decoding(&options);
    return status == e_success ? EXIT_SUCCESS : EXIT_FAILURE;
}
