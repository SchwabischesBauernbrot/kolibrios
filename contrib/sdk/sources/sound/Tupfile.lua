if tup.getconfig("NO_FASM") ~= "" then return end

SOURCES = {
    "src/*.asm",
    extra_inputs = {
        "src/*.inc"
    }
}

OBJS = {}

tup.append_table(OBJS, tup.foreach_rule(SOURCES, "fasm %f %o", "%B.o"))

tup.rule(OBJS, "ar -rcs %o %f", "libsound.a")
