if tup.getconfig("NO_FASM") ~= "" then return end
tup.rule("feedflow.asm", "fasm %f %o " .. tup.getconfig("KPACK_CMD"), "feedflow")
