if tup.getconfig("NO_TCC") ~= "" or tup.getconfig("NO_FASM") ~= "" then return end

HELPERDIR = (tup.getconfig("HELPERDIR") == "") and "../.." or tup.getconfig("HELPERDIR")
tup.include(HELPERDIR .. "/use_tcc.lua")
CFLAGS += " -I" .. tup.getvariantdir()

if tup.getconfig("LANG") == "ru_RU"
then C_LANG = "LANG_RUS"
else C_LANG = "LANG_ENG" -- this includes default case without config
end

if tup.getconfig("TUP_PLATFORM") == "win32"
-- on win32 '#' is not a special character, but backslash and quotes would be printed as is
then tup.rule('echo #define ' .. C_LANG .. ' 1 > %o', {"lang.h"})
-- on unix '#' should be escaped
else tup.rule('echo "#define" ' .. C_LANG .. ' 1 > %o', {"lang.h"})
end

LIBS = ""

local headers = {
    "types.h",
    "prototypes.h",
    "globals.h",
    "all.h",
    "program_console.h"
}

local Modules = {
    "modules/module_alias.c",
    "modules/module_command.c",
    "modules/module_executable.c",
    "modules/module_parameters.c",
    "modules/module_program.c",
    "modules/module_script.c",
}

local extra_inputs = {}
tup.append_table(extra_inputs, Modules)
tup.append_table(extra_inputs, headers)

table.insert(extra_inputs, "lang.h")

link_tcc({"shell.c", extra_inputs = extra_inputs}, "shell"); 
