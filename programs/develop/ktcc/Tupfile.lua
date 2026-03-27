LIBS = {
    tup.getcwd() .. "/libc.obj/source/crt0.o",
    tup.getcwd() .. "/lib/libcryptal/libcryptal.a",
    tup.getcwd() .. "/lib/libshell/libshell.a",
}

tup.foreach_rule(LIBS, "cp %f %o", { tup.getcwd() .. "/bin/lib/%b", "<tcc_base_libs>" })
