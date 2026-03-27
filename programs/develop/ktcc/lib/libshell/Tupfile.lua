
CFLAGS = "-c -I. -I../../libc.obj/include"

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

tup.foreach_rule(SOURCES, "kos32-tcc " .. CFLAGS .. " %f", "%B.o")

tup.rule("*.o", "ar -rcs %o %f", "libshell.a")
