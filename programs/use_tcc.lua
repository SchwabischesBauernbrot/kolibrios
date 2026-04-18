KTCC_TRUNK = tup.getcwd() .. "/develop/ktcc/trunk/"

TCC = "kos32-tcc -B" .. tup.getvariantdir() .. "/develop/ktcc/trunk/bin"

CFLAGS = "-I" .. KTCC_TRUNK .. "libc.obj/include -L" .. KTCC_TRUNK .. "bin/lib"
LFLAGS = ""
LIBS = ""

OBJS = {}

local LIST_OF_LIBS = {}

if not (tup.getconfig("NO_FASM") ~= "") then
  tup.append_table(LIST_OF_LIBS, {
    "crt0.o",
    "libsound.a",
    "tiny.o"
  })
end

if not (tup.getconfig("NO_TCC") ~= "") then
  tup.append_table(LIST_OF_LIBS, {
    "libcryptal.a",
    "libshell.a",
  })
end

if (not (tup.getconfig("NO_FASM") ~= "")) and
   (not (tup.getconfig("NO_TCC") ~= ""))
then
  tup.append_table(LIST_OF_LIBS, {
    "libtcc1.a",
  })
end

function compile_tcc(input, output)
  if not output then output = '%B.o' end
  tup.append_table(OBJS,
    tup.foreach_rule(input, TCC .. " -c " .. CFLAGS .. " %f -o %o", output)
  )
end

function link_tcc(input, output)
  if not output then input, output = OBJS, input end

  if type(input) ~= "table" then
    input = { input }
  end

  if not input.extra_inputs then
    input.extra_inputs = {}
  end

  for _, v in pairs(LIST_OF_LIBS) do
    table.insert(input.extra_inputs, KTCC_TRUNK .. "<" .. v .. ">")
  end

  table.insert(input.extra_inputs, KTCC_TRUNK .. "bin/lib/*.def")

  tup.rule(input,
    TCC .. " " .. CFLAGS .. " " .. LFLAGS .. " " .. "%f -o %o " .. LIBS .. " " .. tup.getconfig("KPACK_CMD"),
    output)
end
