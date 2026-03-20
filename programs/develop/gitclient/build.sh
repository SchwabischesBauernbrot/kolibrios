#!/bin/bash
KTCC_DIR=../ktcc/trunk
KTCC_BIN=$KTCC_DIR/bin/kos32-tcc
KTCC_INCLUDE_DIR=$KTCC_DIR/libc.obj/include
$KTCC_BIN hash_task.c -o hash_task -I$KTCC_INCLUDE_DIR -Llib -lcryptal 