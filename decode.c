#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "encode.h"

/* Read and validate decode arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (argv[1] == NULL || argv[2] == NULL)
    {
        return e_failure;
    }

    if (strcmp(argv[1], "-d") == 0)
    {
        decInfo->stego_image_fname = argv[2];
        decInfo->output_fname = "decoded";

        return e_success;
    }

    return e_failure;
}

/* Open stego image */
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_output = NULL;

    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    return e_success;
}

/* Decode one byte from LSB */
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    unsigned char value = 0;

    for (int i = 0; i < 8; i++)
    {
        int bit = (unsigned char)image_buffer[i] & 1;
        value = (value << 1) | bit;
    }

    *data = (char)value;

    return e_success;
}

/* Decode magic string */
Status decode_magic_string(DecodeInfo *decInfo)
{
    char magic_string[strlen(MAGIC_STRING) + 1];
    char image_buffer[8];

    for (int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        if (fread(image_buffer, 1, 8,
                  decInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }

        decode_byte_from_lsb(&magic_string[i], image_buffer);
    }

    magic_string[strlen(MAGIC_STRING)] = '\0';

    if (strcmp(magic_string, MAGIC_STRING) == 0)
    {
        strcpy(decInfo->magic_string, magic_string);
        return e_success;
    }

    return e_failure;
}

/* Decode 32-bit integer from image */
Status decode_size_from_lsb(int *size, FILE *fptr)
{
    char image_buffer[32];
    unsigned char *ptr = (unsigned char *)size;

    for (int i = 0; i < 4; i++)
    {
        if (fread(image_buffer, 1, 8, fptr) != 8)
        {
            return e_failure;
        }

        decode_byte_from_lsb((char *)&ptr[i], image_buffer);
    }

    return e_success;
}

/* Decode secret file extension */
Status decode_secret_file_extn(char *image_buffer,
                               char *extn_secret_file,
                               int size)
{
    for (int i = 0; i < size; i++)
    {
        decode_byte_from_lsb(&extn_secret_file[i],
                             image_buffer + (i * 8));
    }

    extn_secret_file[size] = '\0';

    return e_success;
}

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    int size;

    if (decode_size_from_lsb(&size, decInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    if (size < 0)
    {
        return e_failure;
    }

    decInfo->size_secret_file = size;

    return e_success;
}

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char image_buffer[800];
    char secret_data[100];

    long remaining_size = decInfo->size_secret_file;

    while (remaining_size > 0)
    {
        int bytes = (remaining_size > 100) ? 100 : remaining_size;

        if (fread(image_buffer, 1, bytes * 8,
                  decInfo->fptr_stego_image) != bytes * 8)
        {
            return e_failure;
        }

        for (int i = 0; i < bytes; i++)
        {
            decode_byte_from_lsb(&secret_data[i],
                                 image_buffer + (i * 8));
        }

        if (fwrite(secret_data, 1, bytes,
                   decInfo->fptr_output) != bytes)
        {
            return e_failure;
        }

        remaining_size -= bytes;
    }

    return e_success;
}

/* Complete decoding process */
Status do_decoding(DecodeInfo *decInfo)
{
    char image_buffer[32];
    int extn_size;
    char extn_buffer[32];
    char output_name[256];

    /* Step 1: Open image */
    //printf("Opening stego image...\n");

    if (open_decode_files(decInfo) == e_failure)
    {
        printf("File opening failed\n");
        return e_failure;
    }

    //printf("Stego image opened successfully\n");

    /* Step 2: Skip BMP header */
    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0)
    {
        goto failure;
    }

    /* Step 3: Decode magic string */
    //printf("Decoding magic string...\n");

    if (decode_magic_string(decInfo) == e_failure)
    {
        printf("Magic string decoding failed\n");
        goto failure;
    }

    printf("Magic string decoded successfully\n");

    /* Step 4: Decode extension size */
    //printf("Decoding extension size...\n");

    if (decode_size_from_lsb(&extn_size,
                             decInfo->fptr_stego_image) == e_failure)
    {
        goto failure;
    }

    //printf("Decoded extension size = %d\n", extn_size);

    if (extn_size <= 0 ||
        extn_size >= sizeof(decInfo->extn_secret_file))
    {
        printf("Invalid extension size\n");
        goto failure;
    }

    /* Step 5: Decode extension */
    //printf("Decoding secret file extension...\n");

    if (fread(extn_buffer, 1, extn_size * 8,
              decInfo->fptr_stego_image) != extn_size * 8)
    {
        goto failure;
    }

    if (decode_secret_file_extn(extn_buffer,
                                decInfo->extn_secret_file,
                                extn_size) == e_failure)
    {
        goto failure;
    }

   // printf("Secret extension: %s\n",
        //    decInfo->extn_secret_file);

    /* Step 6: Create output filename */
    if (strcmp(decInfo->output_fname, "decoded") == 0)
    {
        snprintf(output_name, sizeof(output_name),
                 "decoded%s", decInfo->extn_secret_file);

        decInfo->output_fname = output_name;
    }

    /* Step 7: Open output file */
    decInfo->fptr_output =
        fopen(decInfo->output_fname, "wb");

    if (decInfo->fptr_output == NULL)
    {
        perror("Output file fopen");
        goto failure;
    }

    //printf("Output file opened successfully\n");

    /* Step 8: Decode secret file size */
   // printf("Decoding secret file size...\n");

    if (decode_secret_file_size(decInfo) == e_failure)
    {
        printf("Secret file size decoding failed\n");
        goto failure;
    }

    printf("Secret file size: %ld\n",
           decInfo->size_secret_file);

    /* Step 9: Decode secret file data */
    //printf("Decoding secret file data...\n");

    if (decode_secret_file_data(decInfo) == e_failure)
    {
        printf("Secret file data decoding failed\n");
        goto failure;
    }

    printf("Secret file data decoded successfully\n");

    /* Step 10: Close files */
    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_output);

    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_output = NULL;

    //printf("Decoding completed successfully\n");

    return e_success;

failure:

    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }

    if (decInfo->fptr_output != NULL)
    {
        fclose(decInfo->fptr_output);
        decInfo->fptr_output = NULL;
    }

    return e_failure;
}
