if tup.getconfig("NO_TCC") ~= "" or tup.getconfig("NO_FASM") ~= "" then
    return
end

HELPERDIR = (tup.getconfig("HELPERDIR") == "") and "../.." or tup.getconfig("HELPERDIR")
tup.include(HELPERDIR .. "/use_tcc.lua")
CFLAGS += " -I" .. tup.getvariantdir()

link_tcc({
    "shell.c",
    "globals.c",
    "locale/locale.c",
    "cmd/cmd.c",
    "cmd/cmd_about.c",
    "cmd/cmd_alias.c",
    "cmd/cmd_cd.c",
    "cmd/cmd_clear.c",
    "cmd/cmd_cp.c",
    "cmd/cmd_date.c",
    "cmd/cmd_echo.c",
    "cmd/cmd_exit.c",
    "cmd/cmd_free.c",
    "cmd/cmd_help.c",
    "cmd/cmd_history.c",
    "cmd/cmd_kfetch.c",
    "cmd/cmd_pkill.c",
    "cmd/cmd_ps.c",
    "cmd/cmd_kill.c",
    "cmd/cmd_ls.c",
    "cmd/cmd_lsmod.c",
    "cmd/cmd_mkdir.c",
    "cmd/cmd_mkdir.c",
    "cmd/cmd_more.c",
    "cmd/cmd_mv.c",
    "cmd/cmd_pwd.c",
    "cmd/cmd_reboot.c",
    "cmd/cmd_ren.c",
    "cmd/cmd_rm.c",
    "cmd/cmd_rmdir.c",
    "cmd/cmd_shutdown.c",
    "cmd/cmd_sleep.c",
    "cmd/cmd_touch.c",
    "cmd/cmd_uptime.c",
    "cmd/cmd_ver.c",
    "cmd/cmd_waitfor.c",
    "modules/module_alias.c",
    "modules/module_command.c",
    "modules/module_executable.c",
    "modules/module_parameters.c",
    "modules/module_program_console.c",
    "modules/module_program.c",
    "modules/module_script.c",
    extra_inputs = { "types.h", "funcs.h", "prototypes.h", "globals.h", "program_console.h" },
}, "shell")
