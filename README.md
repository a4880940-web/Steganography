# Steganography
Image Steganography using LSB technique in C 

##Description
This project implements image steganography using the Least Significant Bit(LSB) technique.

## Technologies Used
- C Programming
- Pointers
- File Handling
- Bitwise Operators
- Structures

## Features
- Encode secret data into BMP images
- Decode hidden data from BMP imahes
- Supports secret text files

## How to compile
 gcc *.c
## How to RUN
### Encoding 
./a.out -e beautiful.bmp secret.txt
### Decoding
./a.out -d stego.bmp

 
