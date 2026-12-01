/*
File        - types.h
Name        - Ajinkya Ananda Mhangore
Date        - 01-12-2026
Description - Defines the operation and status values used by the project.
              Groups the file names and optional signature from the command line.
*/

#ifndef TYPES_H
#define TYPES_H

typedef enum
{
    e_success,
    e_failure
} Status;

typedef enum
{
    e_encode,
    e_decode,
    e_unsupported
} OperationType;

typedef struct
{
    OperationType operation;
    const char *image_name;
    const char *secret_name;
    const char *output_name;
    const char *signature;
} Options;

#endif
