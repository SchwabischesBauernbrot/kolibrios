if tup.getconfig("NO_TCC") ~= "" then return end

HELPERDIR = (tup.getconfig("HELPERDIR") == "") and "../../../../.." or tup.getconfig("HELPERDIR")
tup.include(HELPERDIR .. "/use_tcc.lua")

CFLAGS += "-c -I. -I../../libc.obj/include"

SOURCES = {
    "aes.c",
    "arcfour.c",
    "base64.c",
    "des.c",
    "md2.c",
    "md5.c",
    "rot-13.c",
    "sha1.c",
    "sha256.c"
}

compile_tcc(SOURCES)

tup.rule(OBJS, "ar -rcs %o %f", "libcryptal.a")
