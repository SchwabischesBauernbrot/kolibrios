if tup.getconfig("NO_FASM") ~= "" then return end
ROOT = "../.."
tup.rule("vboxguest.asm", "fasm -m 65535 %f %o " .. tup.getconfig("PESTRIP_CMD") .. tup.getconfig("KPACK_CMD"), "%B.sys")
