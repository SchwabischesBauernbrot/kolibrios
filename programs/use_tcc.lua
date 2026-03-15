KTCC_TRUNK = tup.getcwd() .. "/develop/ktcc/trunk/"

TCC = "kos32-tcc -B" .. KTCC_TRUNK .. "bin"

CFLAGS = "-I" .. KTCC_TRUNK .. "libc.obj/include "
LFLAGS = ""
LIBS = ""

OBJS = {}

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

  table.insert(input.extra_inputs, KTCC_TRUNK .. "<tcc_base_libs>")

  tup.rule(input,
    TCC .. " " .. CFLAGS .. " " .. LFLAGS .. " " .. "%f -o %o " .. LIBS .. " " .. tup.getconfig("KPACK_CMD"),
    output)
end
