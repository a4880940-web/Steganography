#ifndef DECODE_H
#define DECODE_H
#include <stdio.h>
#include "common.h"
#include "types.h"


typedef struct _DecodeInfo
{
     /* Stego Image info */
     char *stego_image_fname;
     FILE *fptr_stego_image;  

     /* outut secret file info */
     char *output_fname;
     FILE *fptr_output;

     /*Magic string*/
     char magic_string[3];

     /*secret file extension*/
      char extn_secret_file[5];

     /*secret file data*/
       char secret_data[100];

     /*secret file size*/
       long size_secret_file;

}DecodeInfo;


Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

Status open_decode_files(DecodeInfo *decInfo);

Status do_decoding(DecodeInfo *decInfo);

Status decode_magic_string(DecodeInfo *decInfo);

Status decode_secret_file_extn(char *image_buffer,char *extn_secret_file, int size);

Status decode_secret_file_size(DecodeInfo *decInfo);

Status decode_secret_file_data(DecodeInfo *decInfo);

Status decode_byte_from_lsb(char *data, char *image_buffer);

#endif