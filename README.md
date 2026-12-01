# LSB Image Steganography in C

I built this command-line project during my Advanced Embedded Systems training at Emertxe. It hides a file inside a 24-bit BMP picture and recovers the original bytes using C.

## Demo
https://private-user-images.githubusercontent.com/293743918/724920187-4f26594b-edf4-4034-ba46-b5fb01b42c67.mp4?jwt=eyJ0eXAiOiJKV1QiLCJhbGciOiJIUzI1NiJ9.eyJpc3MiOiJnaXRodWIuY29tIiwiYXVkIjoicmF3LmdpdGh1YnVzZXJjb250ZW50LmNvbSIsImtleSI6ImtleTUiLCJleHAiOjE3OTYxMjQ2MzUsIm5iZiI6MTc5NjEyNDMzNSwicGF0aCI6Ii8yOTM3NDM5MTgvNzI0OTIwMTg3LTRmMjY1OTRiLWVkZjQtNDAzNC1iYTQ2LWI1ZmIwMWI0MmM2Ny5tcDQ_WC1BbXotQWxnb3JpdGhtPUFXUzQtSE1BQy1TSEEyNTYmWC1BbXotQ3JlZGVudGlhbD1BS0lBVkNPRFlMU0E1M1BRSzRaQSUyRjIwMjYxMjAxJTJGdXMtZWFzdC0xJTJGczMlMkZhd3M0X3JlcXVlc3QmWC1BbXotRGF0ZT0yMDI2MTIwMVQxMTI1MzVaJlgtQW16LUV4cGlyZXM9MzAwJlgtQW16LVNpZ25hdHVyZT05MjE1MGU0Yjg5YTM2MzIxMDA4MzA2ODM2MTU2Nzk4MDZlMDBkYTNhNDJhOGRkMzYwNmMzYzg2YWIwYTgyZjc2JlgtQW16LVNpZ25lZEhlYWRlcnM9aG9zdCZyZXNwb25zZS1jb250ZW50LXR5cGU9dmlkZW8lMkZtcDQifQ.Evfn93K6y2pFikc89K0JKrdOaYsLkQYeqkWvqpds05Q
![The original BMP and the encoded BMP look alike. The 27-byte sample was recovered exactly.](docs/before-after.png)

The included `note.txt` contains **Hello from Ajinkya Mhangore**. In this run, 178 colour values changed by one level each. Both pictures were 2,359,351 bytes, and the recovered file matched the original byte for byte. The preview shows the original BMP and the encoded copy at a smaller display size.

## Overview

A picture stores numbers for its colours. The rightmost bit of each colour byte is its least significant bit (LSB). The encoder puts one message bit in that position. Eight colour bytes carry one byte of the hidden file. The decoder reads those positions in the same order to rebuild the file.

## Features

- Hide a non-empty text or binary file in an uncompressed 24-bit BMP.
- Recover its original bytes and save it using the stored extension.
- Use the default `#*` signature or choose a custom marker with `-p`.
- Check the image header and available space before writing.
- Preserve row padding and the unused parts of the picture.
- Report existing output names so an earlier file is safe during a second run.

## Technologies used

| Tool or concept | What I used it for |
| --- | --- |
| C11 and GCC | Compile four C source files into one command-line program |
| Bitwise operators | Extract message bits, replace a colour byte’s low bit and rebuild bytes |
| Binary file I/O | Read BMP headers, copy image bytes and recover the file |
| Structures and pointers | Share the current image position and file handles between functions |
| GNU Make and GitHub Actions | Rebuild the project and run repeatable tests on Linux |

## Project structure

| Location | Contents |
| --- | --- |
| Repository root | The C sources and headers, `beautiful.bmp`, `note.txt`, `Makefile`, [technical notes](Documentation.txt) and [.gitignore](.gitignore) |
| [docs](docs/) | Original and encoded picture comparison |
| [tests](tests/) | An automated check of the demo and its error cases |
| [.github/workflows](.github/workflows/) | The build and test workflow |

## File descriptions

| File | Responsibility |
| --- | --- |
| [test_encode.c](test_encode.c) | Contains `main()`. Reads arguments and selects encoding or decoding. |
| [encode.c](encode.c) | Checks capacity, hides the file details and payload, and copies the rest of the picture. |
| [encode.h](encode.h) | Defines `EncodeInfo` and declares the encoder entry point. |
| [decode.c](decode.c) | Checks the signature, reads lengths and restores the hidden bytes. |
| [decode.h](decode.h) | Declares the decoder entry point. |
| [common.c](common.c) | Reads BMP headers, handles row boundaries and manages files. |
| [common.h](common.h) | Defines the standard marker, bitmap state and shared function declarations. |
| [types.h](types.h) | Defines the operation, return status and command options. |

## Build and execution

Open the folder containing `README.md` in VS Code and select **Terminal → New Terminal**. The sample note is already included. Use a fresh output name each time you run the demo.

### Windows PowerShell

Use a C11-capable GCC installed on Windows. Run each line separately.

```powershell
gcc -std=c11 -Wall -Wextra test_encode.c encode.c decode.c common.c -o lsb_steg.exe
.\lsb_steg.exe -e beautiful.bmp note.txt my_picture.bmp
.\lsb_steg.exe -d my_picture.bmp answer.txt
fc.exe /b note.txt answer.txt
Get-Content answer.txt
```

The encoder and decoder each report **27 bytes**. The file comparison should report that it found no differences. The last command displays the note.

### Ubuntu or WSL

With GCC and Make installed, run these commands from the same folder.

```bash
make
./lsb_steg -e beautiful.bmp note.txt my_picture.bmp
./lsb_steg -d my_picture.bmp answer.txt
cmp note.txt answer.txt && echo "PASS - exact match"
```

To try a marker, add `-p LAB` to both the encode and decode commands and choose fresh output names. Without explicit output names, encoding creates `steged_img.bmp`. Decoding a hidden text file creates `decoded.txt`. Run `./lsb_steg --help` or `.\lsb_steg.exe --help` for both command formats.

## Key concepts

The encoder stores the signature, extension length, extension, file size and file contents in that order. The image header tells the program where the pixels begin. Only colour bytes count toward capacity. The marker identifies the format. Anyone who knows the format can read the hidden data, and editing or converting the image can damage it. [Format details and worked capacity example](Documentation.txt)

## Testing

Run `make test` on Ubuntu or WSL. The test script uses temporary output files, so it can run repeatedly. It checks the text round trip, binary data with a custom marker, an incorrect marker, an original image with no hidden note, an empty note, an oversized message and an existing output file. The same checks run on GitHub when a push or pull request triggers the workflow. [Test script](tests/roundtrip.sh) · [Build workflow](.github/workflows/c-build.yml)

## Learning outcomes

- I learned to change one bit while keeping the other seven bits of a byte intact.
- I learned why BMP rows sometimes contain padding and why the encoder and decoder must agree on which bytes to use.
- I learned to test both results separately. The picture should still open, and the recovered file should match the input byte for byte.

## Author

**Ajinkya Ananda Mhangore** · Electronics and Telecommunication Engineering  
[GitHub profile](https://github.com/Ajinkyamhangore) · [My Address Book project in C](https://github.com/Ajinkyamhangore/Address-Book)

The project brief, starter layout and sample BMP came from the Emertxe training materials. [Public project requirements](https://www.emertxe.com/embedded-programming/embedded-c-projects/lsb-steganography.pdf)
