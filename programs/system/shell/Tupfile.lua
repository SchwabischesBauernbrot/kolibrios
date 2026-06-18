if tup.getconfig("NO_TCC") ~= "" or tup.getconfig("NO_FASM") ~= "" then return end

HELPERDIR = (tup.getconfig("HELPERDIR") == "") and "../.." or tup.getconfig("HELPERDIR")
tup.include(HELPERDIR .. "/use_tcc.lua")
CFLAGS += " -I" .. tup.getvariantdir()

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


link_tcc({"shell.c", "locale/locale.c", extra_inputs = extra_inputs}, "shell"); 
