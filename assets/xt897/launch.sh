#!/bin/sh
MYDIR=`dirname "$0"`

cd $MYDIR
export HOME=`pwd`
export PATH=$HOME:$PATH
export SDL_VIDEODRIVER=NDS
export NDS_DEBUG_LEVEL=ERROR
export HACKLIB=$HOME/hack/lib/libdtr.so
export LD_LIBRARY_PATH=$HOME/hack/lib:/usr/local/lib:$LD_LIBRARY_PATH

sudo gamemode
#sv=`cat /proc/sys/vm/swappiness`
#echo 10 | sudo tee /proc/sys/vm/swappiness

LD_PRELOAD=$HACKLIB ./drastic "$@"
sync

#echo $sv | sudo tee /proc/sys/vm/swappiness
