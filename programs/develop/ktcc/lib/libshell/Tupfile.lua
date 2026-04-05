if tup.getconfig("NO_TCC") ~= "" then return end


HELPERDIR = (tup.getconfig("HELPERDIR") == "") and "../../../../.." or tup.getconfig("HELPERDIR")
tup.include(HELPERDIR .. "/use_tcc.lua")


CFLAGS += "-c -I. -I../../libc.obj/include"

SOURCES = {
    "shell_cls.c",
    "shell_exit.c",
    "shell_get_pid.c",
    "shell_getc.c",
    "shell_gets.c",
    "shell_init.c",
    "shell_ping.c",
    "shell_printf.c",
    "shell_putc.c",
    "shell_puts.c",
}

compile_tcc(SOURCES)

tup.rule(OBJS, "ar -rcs %o %f", "libshell.a")
