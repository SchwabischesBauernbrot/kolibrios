if tup.getconfig("NO_TCC") ~= "" then
    return
end

function AddPrefix(prefix, t)
    for i, v in pairs(t) do
        t[i] = prefix .. v
    end
    return t
end

CC = "kos32-tcc"

CFLAGS = " -r -nostdinc -nostdlib -DGNUC -D_BUILD_LIBC -Wall -Werror"
INCLUDES = " -I../include"

GAS_SRC = {
    "setjmp/setjmp.s",
    "setjmp/longjmp.s",
    "math/round.s",
    "math/atan.s",
    "math/pow2.s",
    "math/log10.s",
    "math/exp.s",
    "math/pow10.s",
    "math/log.s",
    "math/pow.s",
    "math/ceil.s",
    "math/cos.s",
    "math/sin.s",
    "math/asin.s",
    "math/modf.s",
    "math/floor.s",
    "math/fabs.s",
    "math/fmod.s",
    "math/log2.s",
    "math/acos.s",
    "math/modfl.s",
    "math/atan2.s",
    "math/sqrt.s",
    "math/tan.s",
    "string/memset.s",
    "string/memmove.s",
}

LIBC_OBJS = { "libc.c" }

tup.append_table(LIBC_OBJS, tup.foreach_rule(GAS_SRC, "as --32 %f -o %o", "%B.o"))

tup.rule(LIBC_OBJS, CC .. CFLAGS .. INCLUDES .. " %f -o %o " .. " && strip %o --strip-unneeded ", "libc.o")
tup.rule("libc.o", "objconv -fcoff32 %f %o " .. tup.getconfig("KPACK_CMD"), "%B.obj")

CRT0_ASM_SRC = AddPrefix("crt/", {
    "crt0.asm",
})
CRT_C_SRC = AddPrefix("crt/", {
    "crt_exit.c",
})

tup.rule(CRT0_ASM_SRC, "fasm %f %o", "%B.obj")
tup.rule(CRT_C_SRC, CC .. " -c -nostdinc -nostdlib" .. " -I../include" .. " %f -o %o", "%B.o")

tup.rule({ "crt0.obj", "crt_exit.o" }, "ld -r %f -o %o -m elf_i386", "crt0.o")
