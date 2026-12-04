#!/bin/sh
MYDIR=`dirname "$0"`

export HOME=$MYDIR
export PATH=$MYDIR:$PATH
export SDL_VIDEODRIVER=NDS
export NDS_DEBUG_LEVEL=ERROR

sudo gamemode
#sv=`cat /proc/sys/vm/swappiness`
#echo 10 | sudo tee /proc/sys/vm/swappiness

cd $MYDIR

export HACKLIB=`pwd`/hack/lib/libdtr.so
export LD_LIBRARY_PATH=`pwd`/hack/lib:/usr/local/lib:$LD_LIBRARY_PATH

LD_PRELOAD=$HACKLIB ./drastic "$@"
sync

#echo $sv | sudo tee /proc/sys/vm/swappiness
