
CFLAGS = "-c -I. -I../../libc.obj/include"

SOURCES = {
    "aes.c",
    "arcfour.c",
    "base64.c",
    "des.c",
    "md2.c",
    "md5.c",
    "rot-13.c",
    "sha1.c",
    "sha256.c",    
}

tup.foreach_rule(SOURCES, "kos32-tcc " .. CFLAGS .. " %f", "%B.o")

tup.rule("*.o", "ar -rcs %o %f", "libcryptal.a")
