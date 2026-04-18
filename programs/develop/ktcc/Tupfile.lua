local LIBS = {}

if not (tup.getconfig("NO_FASM") ~= "") then
    tup.append_table(LIBS, {
        tup.getcwd() .. "/libc.obj/source/crt0.o",
        tup.getcwd() .. "/../../../../contrib/sdk/sources/sound/libsound.a",
        tup.getcwd() .. "/lib/tiny/tiny.o"
    })
end

if not (tup.getconfig("NO_TCC") ~= "") then
    tup.append_table(LIBS, {
        tup.getcwd() .. "/lib/libcryptal/libcryptal.a",
        tup.getcwd() .. "/lib/libshell/libshell.a",
    })
end


if (not (tup.getconfig("NO_FASM") ~= "")) and
   (not (tup.getconfig("NO_TCC") ~= "")) then
    tup.append_table(LIBS, {
        tup.getcwd() .. "/libc.obj/source/libtcc1/libtcc1.a",
    })
end

tup.foreach_rule(LIBS, "cp %f %o", { tup.getcwd() .. "/bin/lib/%b", "<%b>" })
