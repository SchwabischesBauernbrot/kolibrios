CC = kos32-gcc
LD = kos32-ld
OBJCOPY = kos32-objcopy

SDK_DIR = ../../..
LDFLAGS = -nostdlib -static --image-base 0 -T $(SDK_DIR)/sources/newlib/app.lds --subsystem native
CFLAGS = -c -fno-ident -O2 -fomit-frame-pointer -U__WIN32__ -U_Win32 -U_WIN32 -U__MINGW32__ -UWIN32 -D_KOLIBRI
CFLAGS += -DLOAD_JPG -DLOAD_PNG -DLOAD_BMP -DLOAD_GIF -DLOAD_LBM -DLOAD_PCX -DLOAD_PNM \
		-DLOAD_TGA -DLOAD_XCF -DLOAD_XPM -DLOAD_XV -DLOAD_SVG -DLOAD_QOI
CFLAGS += -DSDL_IMAGE_SAVE_JPG=1 -DSDL_IMAGE_SAVE_PNG=1
LIBS = -lSDL2_image -lSDL2 -ljpeg -lpng16 -lz.dll -lgcc -lc.dll -lc -lsound

INCLUDES = -I $(SDK_DIR)/sources/newlib/libc/include -I../include/ -I../../SDL2-2.30.7/include/
LIBPATH = -L $(SDK_DIR)/lib -L /home/autobuild/tools/win32/mingw32/lib

default: examples

examples: $(OBJECTS) Makefile
	$(CC) $(CFLAGS) $(INCLUDES) -o showanim.o showanim.c
	$(CC) $(CFLAGS) $(INCLUDES) -o showimage.o showimage.c
	$(LD) $(LDFLAGS) $(LIBPATH) --subsystem native -o showanim showanim.o $(LIBS)
	$(LD) $(LDFLAGS) $(LIBPATH) --subsystem native -o showimage showimage.o $(LIBS)
	kos32-strip -s showanim -o showanim
	kos32-strip -s showimage -o showimage
	kos32-objcopy showanim -O binary
	kos32-objcopy showimage -O binary
	rm showanim.o
	rm showimage.o

clean:
	rm showanim
	rm showimage
