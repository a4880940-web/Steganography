/*
  Name: Anusha K
  Batch: 26018F_300
  Description: Developed an image steganography application using the C programming language to securely hide secret text files inside BMP images using the Least Significant Bit (LSB) technique.
  The project implements two main operations:
  Encoding: Hides secret file data inside a BMP image by modifying the least significant bits of image pixels.
  Decoding: Extracts the hidden secret file from the encoded image and reconstructs the original data.
  Concepts Used:File Handling,Pointers and Structures,Bitwise Operators,Dynamic Memory Concepts,LSB (Least Significant Bit) Technique,Command-Line Argument Handling.

*/

#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include<string.h>

OperationType check_operation_type(char *);

int main(int argc, char *argv[]) // .aout -e <source_file> <secret_data_file> <optional>
{
    if(argc<2)
    {
        printf("insufficient arguments\n");
        return 1;
    }
    //step 1 -> check check_operation_type(argv[1]) is returning e_encode or not
    if(check_operation_type(argv[1])==e_encode)
    {
       EncodeInfo encInfo; // yes -> EncodeInfo encInfo;
        if(read_and_validate_encode_args(argv,&encInfo)==e_success) // check read_and_validate_encode_args(argv, &encInfo) is returning e_success or e_failure
        {
            printf("read and validate arguments are successfull\n");// success -> print success msg 

            if(do_encoding(&encInfo)==e_success) // check do_encoding(&encInfo) is returning e_success or e_failure
            {
                printf("Encoding completed suuccesfully\n");// success -> print success msg and stop
            }
            else 
            {
                printf("Encoding failed\n");   // failure -> print error msg and stop
                return 1;
            }
        }
        else
        {
            printf("read and validate arguments are failed\n");
            return 1;
        }
    }
    else if (check_operation_type(argv[1]) == e_decode)
    {
        DecodeInfo decInfo;

        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("Read and validate arguments are successful\n");

            if (do_decoding(&decInfo) == e_success)
            {
                printf("Decoding completed successfully\n");
            }
            else
            {
                printf("Decoding failed\n");
                return 1;
            }
        }
        else
        {
            printf("Read and validate arguments failed\n");
            return 1;
        }
    }

    else
    {
        printf("Invalid operation type\n");
        return 1;
    }

    return 0;
}                            
                                    

OperationType check_operation_type(char *symbol)
{
    //step 1 -> check symbol is -e or not
    if(strcmp(symbol,"-e")==0)
    {
        return e_encode; // yes -> return e_encode
    }

     // step 2 -> check symbol is -d or not
    if(strcmp(symbol,"-d")==0)
    {
        return e_decode;// yes -> return e_decode
    }    
   
     return e_unsupported;    // return e_unsupported
   

}
