#include <stdio.h>
#include "encode.h"

#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    uint size;
    //move file pointer to end and get file size;
    fseek(fptr,0,SEEK_END);
    //GET FILE SIZE;
    size=ftell(fptr);
    //move file pointer back to begining
    rewind(fptr);
    // return secret file size
    return size;

}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */


Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if(argv[2] == NULL || argv[3] == NULL)
    {
        return e_failure;
    }

    // Check source image extension
    char *ext1 = strrchr(argv[2], '.');

    if(ext1 != NULL && strcmp(ext1, ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    // Check secret file extension
    char *ext = strrchr(argv[3], '.');

    if(ext != NULL && strcmp(ext, ".txt") == 0)
    {
        encInfo->secret_fname = argv[3];
        strcpy(encInfo->extn_secret_file, ext);
    }
    else
    {
        return e_failure;
    }

    // Check output image filename
    if(argv[4] != NULL)
    {
        char *ext2 = strrchr(argv[4], '.');

        if(ext2 != NULL && strcmp(ext2, ".bmp") == 0)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            return e_failure;
        }
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    printf("Source filename: %s\n", encInfo->src_image_fname);
    printf("Secret filename: %s\n", encInfo->secret_fname);
    printf("Stego filename: %s\n", encInfo->stego_image_fname);

    // Open source image
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");

    if (encInfo->fptr_src_image == NULL)
    {
        perror("Source image fopen");
        return e_failure;
    }

    // Open secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");

    if (encInfo->fptr_secret == NULL)
    {
        perror("Secret file fopen");
        return e_failure;
    }

    // Open stego image
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");

    if (encInfo->fptr_stego_image == NULL)
    {
        perror("Stego image fopen");
        return e_failure;
    }

    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    // Magic                 = 2 × 8 = 16
    // Extension size        = 4 × 8 = 32
    // Extension             = 4 × 8 = 32
    // Secret size           = 4 × 8 = 32
    // Secret data           = 9 × 8 = 72

    //step 1 -> encInfo -> image_capacity = call get_image_size_for_bmp(encoInfo -> fptr_src_image)
    encInfo->image_capacity=get_image_size_for_bmp(encInfo->fptr_src_image);
    
    //step 2 -> encInfo -> size_secret_file = call get_file_size(encInfo -> fptr_secret)
    encInfo->size_secret_file=get_file_size(encInfo->fptr_secret);

    //step 3 -> check encInfo -> image_capacity > 16 + 32 + (strlen(encInfo -> extn_secret_file) * 8) + 32 + (encInfo -> size_secret_file * 8)
    if (encInfo->image_capacity >(16 + 32 +(strlen(encInfo->extn_secret_file) * 8) +32 + (encInfo->size_secret_file * 8)))
    {
        return e_success; //t -> return e_success;
    }
    else
    {
        return e_failure; //f -> return e_failure
    }  
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    // step 1 -> rewind source file pointer
    rewind(fptr_src_image);
    // declare one character buffer of size 54
    char buffer[54];

    // step 2 -> read 54 bytes from source file fread()
    fread(buffer,54,1,fptr_src_image);

    // step 3 -> write 54 bytes to dest file fwrite()
    fwrite(buffer,54,1,fptr_dest_image);

    return e_success;// return e_success
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    // char buffer[8];
    char buffer[80];
    // repeat this for strlen(magic_string) times from step 1
    for(int i=0;i<strlen(magic_string);i++)
    {
      //step 1 -> read 8 bytes from source file
      fread(buffer,8,1,encInfo->fptr_src_image);

      //step 2 -> call encode_byte_to_lsb(magic_string[i], buffer)
      encode_byte_to_lsb(magic_string[i],buffer);

      //step 3 -> write the buffer into dest file
      fwrite(buffer,8,1,encInfo->fptr_stego_image);
    }
    return e_success;
}    
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    char buffer[32];

    //printf("Extension size before encoding = %d\n", size);

    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        return e_failure;
    }

    encode_size_to_lsb(size, buffer);

    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }

    return e_success;
}
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    // char buffer[8];
    char buffer[8];
    // repeat this for strlen(file_extn) times from step 1   
    for(int i=0;i<strlen(file_extn);i++)
    {
      //step 1 -> read 8 bytes from source file
      if(fread(buffer,1,8,encInfo->fptr_src_image)!=8)
      return e_failure;

      //step 2 -> call encode_byte_to_lsb(file_extn[i], buffer)
      encode_byte_to_lsb(file_extn[i],buffer);

      //step 3 -> write the buffer into dest file
      if(fwrite(buffer,1,8,encInfo->fptr_stego_image)!=8)
      return e_failure;
    }
      return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    // char buffer[32];
    char buffer[32];

    //step 1 -> read 32 bytes from source file
    if(fread(buffer,1,32,encInfo->fptr_src_image)!=32)
        return e_failure;

    //step 2 -> call encode_size_to_lsb(file_size, buffer)
    encode_size_to_lsb(file_size,buffer);

    //step 3 -> write the buffer into dest file
    if(fwrite(buffer,1,32,encInfo->fptr_stego_image)!=32)
        return e_failure;

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[8];

    rewind(encInfo->fptr_secret);

    for(int i = 0; i < encInfo->size_secret_file; i++)
    {
        // Read one character from secret file
        if(fread(&encInfo->secret_data[i], 1, 1,
                 encInfo->fptr_secret) != 1)
        {
            return e_failure;
        }

        // Read 8 bytes from source image
        if(fread(buffer, 1, 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        // Encode secret character
        encode_byte_to_lsb(encInfo->secret_data[i], buffer);

        // Write encoded data
        if(fwrite(buffer, 1, 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, 1, 1, fptr_src) == 1)   // Read remaining bytes
    {
        if(fwrite(&ch, 1, 1, fptr_dest)!=1)
        {
            return e_failure;
        }       // Write to destination
    }

    if(ferror(fptr_src))  // Check if both pointers match
    {
        return e_failure;
    }
    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // Repeat for 8 bits
    for(int i=0;i<8;i++)
    {
         // Extract LSB from data
        int bit=(data>>7)&1;

        // Clear LSB of image byte
        image_buffer[i]=image_buffer[i] & 0xFE;

        // Put data bit into image LSB
        image_buffer[i]=image_buffer[i] | bit;
         
        // Shift data right

        data=data<<1;

    }
    return e_success;

}


Status encode_size_to_lsb(int size, char *imageBuffer)
{
    unsigned char *ptr = (unsigned char *)&size;

    for (int i = 0; i < 4; i++)
    {
        encode_byte_to_lsb(ptr[i], imageBuffer + (i * 8));
    }

    return e_success;
}
Status do_encoding(EncodeInfo *encInfo)
{
    //step 1 -> check open_files(encInfo) is returning e_success or not
    if(open_files(encInfo)==e_failure)
    {
        printf(" Error: opening files failed \n");//no -> print error return e_failure
        return e_failure;
    }
    printf(" Files opened successfully\n");//yes -> print success and goto next step
            
    //step 2 -> check check_capacity(encInfo) is returning e_success or not
    if(check_capacity(encInfo)==e_failure)
    {
        printf(" Error: Image does not have enough capacity\n");
        return e_failure; //no -> print error return e_failure
    }
   // printf("Image has enough capacity\n");//yes -> print success and goto next step
           
    //step 3 -> call copy_bmp_header(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
    if(copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_failure)
    {
        printf("Error: copying BMP header failed\n");
         return e_failure;//no -> print error return e_failure
    }
    //printf("BMP header copying successfully\n ");    //yes -> print success and goto next step
            

    //step 4 -> call encode_magic_string(MAGIC_STRING, encInfo)
    if(encode_magic_string(MAGIC_STRING,encInfo)==e_failure)
    {
        printf(" Error:Magic string encoded failed\n");
        return e_failure;
    }
    printf("Magic string encoded successfully\n");
    //step 5 -> call encode_secret_file_extn_size(strlen(encInfo -> extn_secret_file), encInfo)
    if(encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),encInfo)==e_failure)
    {
        printf("Error: secret extension size  encoding failed\n");
        return e_failure;
    }
    printf("secret extension size encoded successfully\n");
    //step 6 -> call encode_secret_file_extn(encInfo -> extn_secret_file, encInfo)
    if(encode_secret_file_extn(encInfo-> extn_secret_file,encInfo)==e_failure)
    {
        printf("Error:secret extension encoding failed\n");
        return e_failure;
    }
     printf("secret extension encoded successfully\n");

    //step 7 -> call encode_secret_file_size(encInfo ->  size_secret_file, encInfo)
    if(encode_secret_file_size(encInfo->size_secret_file,encInfo)==e_failure)
    {
        printf("Error: secret file size encoding failed\n");
        return e_failure;
    }
    printf("secret file size encoding successfully\n");

    //step 8 -> call encode_secret_file_data(encInfo)
     if(encode_secret_file_data(encInfo)==e_failure)
    {
        printf("Error: secret file data encoding failed\n");
        return e_failure;
    }
    printf("secret file data encoding successfully\n");
       
    //step 9 -> copy_remaining_img_data(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
    if(copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_failure)  
    {
        printf(" Error:copying remaining image data failed\n");
        return e_failure;//no -> print error return e_failure
    }  
   // printf("Encoding completed successfully\n");    
    return e_success;
}