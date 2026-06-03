#!/bin/bash

echo "Setting up Local HTTP Test Server..."
echo "========================================"

mkdir -p ./test_files/server_data
python3 -c "print('NETWORK_TEST_PAYLOAD' * 1024)" > ./test_files/server_data/network_success.txt
python3 -c "print('NETWORK_TEST_PAYLOAD' * 8192)" > ./test_files/server_data/network_large.txt
cp ./test_files/server_data/network_success.txt ./test_files/network_success.txt
cp ./test_files/server_data/network_large.txt ./test_files/network_large.txt

python3 ./http_server.py > /dev/null 2>&1 & SERVER_PID=$!

trap "kill $SERVER_PID 2>/dev/null; rm -rf ./test_files/server_data ./test_files/network_success.txt ./test_files/network_large.txt autorun.dat ./test_files/feedflow_test;  exit" INT TERM EXIT 

fasm ./feedflow_test.asm ./test_files/feedflow_test

echo "Starting Test Suite..."
echo "========================================"

for expected_path in ./test_files/*.expected; do

    test_name=$(basename "$expected_path" .expected)

    if [ "$test_name" == "test_no_params" ]; then
        cmd_args='""'
    elif [ "$test_name" == "test_does_not_exist" ]; then
        cmd_args="/hd0/1/fake_file.xml"
    elif [ "$test_name" == "wrong_params" ]; then
         cmd_args="wrong_params"
    elif [ "$test_name" == "network_success" ]; then
        cmd_args="http://10.0.2.2:8080/network_success.txt"
    elif [ "$test_name" == "network_large" ]; then
        cmd_args="http://10.0.2.2:8080/network_large.txt"
    elif [ "$test_name" == "network_timeout" ]; then
        cmd_args="http://10.0.2.2:8080/timeout"
    elif [ "$test_name" == "network_dns_fail" ]; then
        cmd_args="http://bad_dns/"
    else
        cmd_args="/hd0/1/${test_name}.xml"
    fi

    cat <<EOF | sed 's/$/\r/' > ./autorun.dat
# Syntaxis is: <Program_Name> <Parameter(s)> <Delay_Time>
# Use "parameter value" for parameters with spaces. Use "" if no parameter is required.
# Delay time means how much the system should wait, before running the next line. It is measured in 1/100 seconds.
# If delay is negative, wait for termination of the spawned process. Otherwise, simply wait
#
#/SYS/CROPFLAT          "XS800 YS480"   1       # set limits of screen
#/SYS/LOADDRV           COMMOUSE        1       # serial mouse driver
#/SYS/DEVELOP/BOARD     ""   0  # Load DEBUG board
/SYS/SETUP              BOOT 0  # Load device settings
/SYS/LOADDRV            RDC  0  # videodriver for RDC M2010/M2012
/SYS/@TASKBAR           ""   0  # Start taskbar
/SYS/ESKIN              ""   0  # Set style
/SYS/@ICON              ""   0  # Multithread desktop icons
/SYS/TMPDISK            A0   0  # Add virtual RAM disk /tmp0/1
/SYS/@RESHARE           ""   0  # Shared resources
/SYS/LOADDRV            SDHCI 0 # Start SDHCI driver
/SYS/@DOCKY             ""   0  # Start docky
/SYS/NETWORK/NETCFG     A    0  # Init network driver
/SYS/NETWORK/@ZEROCONF  ""   0  # Network configuration
/SYS/@SS                ASSM 0  # Screensaver
/SYS/@VOLUME            ""   0  # Start volume daemon
/SYS/SEARCHAP           ""   0  # Search and mount additional system directory
/SYS/@HA                ""   0  # Start Hot Angles
### Hello, ASM World! ###
/hd0/1/feedflow_test    $cmd_args   200

EOF

    sync  # flush the file to the physical disk immediately

    mdel -i kolibri.img ::settings/autorun.dat 2>/dev/null || true
    mcopy -i kolibri.img ./autorun.dat ::settings/autorun.dat

    qemu-system-i386 -m 2048 -display none -boot a \
        -netdev user,id=n1 -device rtl8139,netdev=n1 \
        -drive file=kolibri.img,format=raw,if=floppy \
        -drive file=fat:rw:./test_files,format=raw

    if diff -q --strip-trailing-cr "./test_files/output.txt" "$expected_path" > /dev/null; then
        echo "✅ PASS: $test_name"
    else
        echo "❌ FAIL: $test_name"
        diff --strip-trailing-cr "./test_files/output.txt" "$expected_path"
    fi
done

echo "========================================"
echo "Testing Complete!"

