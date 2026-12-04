#!/bin/sh
MYDIR=`dirname "$0"`

export HOME=$MYDIR
export SDL_VIDEODRIVER=NDS
export NDS_DEBUG_LEVEL=ERROR
export HACKLIB=$HOME/hack/lib/libdtr.so
export LD_LIBRARY_PATH=$HOME/hack/lib:$LD_LIBRARY_PATH


if [ -f /mnt/SDCARD/.tmp_update/script/stop_audioserver.sh ]; then
    /mnt/SDCARD/.tmp_update/script/stop_audioserver.sh
else
    killall audioserver
    killall audioserver.mod
fi

sv=`cat /proc/sys/vm/swappiness`
echo 10 > /proc/sys/vm/swappiness
echo performance > /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor

kill -STOP `pidof keymon`

cd $MYDIR
./vol&
./cpuclock 1500
LD_PRELOAD=$HACKLIB ./drastic "$1" > debug.log 2>&1
sync

killall vol

echo $sv > /proc/sys/vm/swappiness
echo ondemand > /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor

kill -CONT `pidof keymon`
