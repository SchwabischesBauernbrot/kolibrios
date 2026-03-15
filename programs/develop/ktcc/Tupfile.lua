LIBS = {
    tup.getcwd() .. "/libc.obj/source/crt0.o"
}

tup.foreach_rule(LIBS, "cp %f %o", { tup.getcwd() .. "/bin/lib/%b", "<tcc_base_libs>" })
