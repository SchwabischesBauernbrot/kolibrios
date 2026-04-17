if tup.getconfig("NO_TCC") ~= "" and tup.getconfig("NO_FASM") ~= "" then return end
if tup.getconfig("HELPERDIR") == ""
then
  HELPERDIR = "../../../programs"
end
tup.include(HELPERDIR .. "/use_tcc.lua")

SRCS = {
    "flpybird.c"
}

link_tcc(SRCS, "flpybird");
