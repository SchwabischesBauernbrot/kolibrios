///////////////////////////////////////////////////////////////////////////////
// \author (c) Marco Paland (info@paland.com)
//             2014-2019, PALANDesign Hannover, Germany
//
// \license The MIT License (MIT)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
//
// \brief Tiny printf, sprintf and snprintf implementation, optimized for speed on
//        embedded systems with a very limited resources.
//        Use this instead of bloated standard/newlib printf.
//        These routines are thread safe and reentrant.
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _STDIO_H_
#define _STDIO_H_

#include <stdarg.h>
#include <stddef.h>

int DLLAPI(puts, const char* str);
int DLLAPI(printf, const char* format, ...);
int DLLAPI(sprintf, char* buffer, const char* format, ...);
int DLLAPI(snprintf, char* buffer, size_t count, const char* format, ...);
int DLLAPI(vsnprintf, char* buffer, size_t count, const char* format, va_list va);
int DLLAPI(vsprintf, char* buffer, const char* format, va_list va);
int DLLAPI(vprintf, const char* format, va_list va);

void DLLAPI(debug_printf, const char* format, ...);

typedef size_t fpos_t;

#define _FILEMODE_R    1 << 0 // Read
#define _FILEMODE_W    1 << 1 // Write
#define _FILEMODE_A    1 << 2 // Append
#define _FILEMODE_PLUS 1 << 3 // Plus

typedef struct FILE_s {
    char* name;
    fpos_t position;
    int error;
    int eof;
    int mode;              // flags _FILEMODE_*
    int __ungetc_emu_buff; // Uses __ungetc_emu (temporary solution!)
} FILE;

#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2

#define BUFSIZ 1024

#define EOF -1

#define FOPEN_MAX 0xffffffff

#define FILENAME_MAX 255

#define L_tmpnam FILENAME_MAX

#define SEEK_CUR 0
#define SEEK_END 1
#define SEEK_SET 2

#define TMP_MAX FOPEN_MAX

#define stderr (FILE*)3
#define stdin  (FILE*)1
#define stdout (FILE*)2

int DLLAPI(fgetc, FILE*);
char* DLLAPI(fgets, char* restrict, int, FILE* restrict);
int DLLAPI(fprintf, FILE* restrict, const char* restrict, ...);
int DLLAPI(fputc, int, FILE*);
int DLLAPI(fputs, const char* restrict, FILE* restrict);
size_t DLLAPI(fread, void* restrict, size_t size, size_t count, FILE* restrict);
int DLLAPI(fscanf, FILE* restrict, const char* restrict, ...);
size_t DLLAPI(fwrite, const void* restrict, size_t size, size_t count, FILE* restrict);
int DLLAPI(getc, FILE*);
#define getc() fgetc(stdin)
int DLLAPI(getchar, void);
int DLLAPI(printf, const char* restrict, ...);
#define putc(ch) fputc(ch, stdout)
int DLLAPI(puts, const char*);
int DLLAPI(scanf, const char* restrict, ...);
char* DLLAPI(gets, char* str);
int DLLAPI(ungetc, int, FILE*);
int DLLAPI(vfprintf, FILE* restrict, const char* restrict, va_list);
int DLLAPI(vfscanf, FILE* restrict, const char* restrict, va_list);
int DLLAPI(vprintf, const char* restrict, va_list);
int DLLAPI(vscanf, const char* restrict, va_list);
int DLLAPI(sscanf, const char*, const char* restrict, ...);
int DLLAPI(vsscanf, const char*, const char*, va_list);

int DLLAPI(remove, const char*);
int DLLAPI(rename, const char*, const char*);
FILE* DLLAPI(tmpfile, void);
char* DLLAPI(tmpnam, char*);

int DLLAPI(fclose, FILE*);
int DLLAPI(fflush, FILE*);
FILE* DLLAPI(fopen, const char* restrict, const char* restrict);
FILE* DLLAPI(freopen, const char* restrict, const char* restrict, FILE* restrict);
void DLLAPI(setbuf, FILE* restrict, char* restrict);
int DLLAPI(setvbuf, FILE* restrict, char* restrict, int, size_t);

int DLLAPI(fgetpos, FILE* restrict, fpos_t* restrict);
int DLLAPI(fseek, FILE*, long, int);
int DLLAPI(fsetpos, FILE*, const fpos_t*);
long DLLAPI(ftell, FILE*);
void DLLAPI(rewind, FILE*);

void DLLAPI(clearerr, FILE*);
// int DLLAPI(feof, FILE*);
int DLLAPI(ferror, FILE*);
void DLLAPI(perror, const char*);

size_t DLLAPI(fread, void* restrict, size_t, size_t, FILE* restrict);

int DLLAPI(getchar, void);

#endif // _STDIO_H_
