if tup.getconfig("NO_FASM") ~= "" then return end
tup.rule("solitare.asm", "fasm %f %o " .. tup.getconfig("KPACK_CMD"), "solitare")
