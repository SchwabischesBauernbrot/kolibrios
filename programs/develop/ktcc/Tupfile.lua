LIBS = {
    tup.getcwd() .. "/libc.obj/source/crt0.o",
    tup.getcwd() .. "/libc.obj/source/libtcc1/libtcc1.a",
    tup.getcwd() .. "/lib/tiny/tiny.o",
    tup.getcwd() .. "/lib/libcryptal/libcryptal.a",
    tup.getcwd() .. "/lib/libshell/libshell.a",
    tup.getcwd() .. "/../../../../contrib/sdk/sources/sound/libsound.a",
}

tup.foreach_rule(LIBS, "cp %f %o", { tup.getcwd() .. "/bin/lib/%b", "<%b>" })
