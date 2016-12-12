# Copyright (c) 2016, The Linux Foundation. All rights reserved.
#
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are
# met:
#     * Redistributions of source code must retain the above copyright
#       notice, this list of conditions and the following disclaimer.
#     * Redistributions in binary form must reproduce the above
#       copyright notice, this list of conditions and the following
#       disclaimer in the documentation and/or other materials provided
#       with the distribution.
#     * Neither the name of The Linux Foundation nor the names of its
#       contributors may be used to endorse or promote products derived
#       from this software without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED "AS IS" AND ANY EXPRESS OR IMPLIED
# WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
# MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NON-INFRINGEMENT
# ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS
# BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
# CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
# SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR
# BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
# WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
# OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN
# IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

if [ -d /system/lib/modules/ ]; then
	modpath=/system/lib/modules
else
	modpath=/kernel-tests/modules/lib/modules/$(uname -r)/extra
fi

test_interval=10
test_grace=1
verbosity=0
# Mount debugfs
mount -t debugfs nodev /sys/kernel/debug 2>/dev/null

ktimetest_mod=${modpath}/ktime_test_module.ko

ktimetest_start="/sys/kernel/debug/ktimetest/start"

ktime_test(){

	insmod $ktimetest_mod interval=$test_interval grace=$test_grace
	if [ $? -ne 0 ]; then
		echo "ERROR: failed to load module $ktime_test_mod"
		exit 1
	fi

	echo 1 > $ktimetest_start

	if [ $verbosity -gt 0 ]; then
		echo "Let ktimers run for $test_interval sec"
	fi
	#let timers run
	sleep $test_interval

	echo 0 > $ktimetest_start

	err_cnt=$(cat $ktimetest_start)
	if [ $verbosity -gt 0 ]; then
		echo "Error count: $err_cnt"
	fi

	#cleanup
	rmmod $ktimetest_mod
	if [ $? -ne 0 ]; then
		echo "Failed to remove module $ktime_test_mod"
		res=1
	fi

	if [ "$err_cnt" -gt 5 ]; then
		echo "ktimetest: Test failed.."
		exit 1
	else
		echo "ktimetest: Test Passed.."
		exit 0
	fi
}

while [ $# -gt 0 ]
do
        case $1 in
        -n | --nominal)
		test_interval=10
		test_grace=2
                shift 1
                ;;
        -r | --repeatability)
		test_interval=60
		test_grace=1
                shift 1
                ;;
        -s | --stress)
		test_interval=30
		test_grace=1
                shift 1
		;;
	-v | --verbosity)
		verbosity=1
		shift 1
		;;
	-c | --custom)
		test_interval=$2
		test_grace=$3
		shift 3
                ;;
        -h | --help | *)
		echo "Usage: $0 [-n | --nominal] [-r | --repeatability] [-s | --stress]"
		echo "	    [-v | --verbosity] [-c | --custom <interval> <grace period>]"
		echo "		interval: jiffies interval for next timer event"
		echo "		grace period: event expiry grace in jiffies"
		exit 1
		;;
		esac
done

ktime_test
