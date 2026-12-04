#!/bin/sh
MYDIR=`dirname "$0"`

export HOME=$MYDIR
export PATH=$MYDIR:$PATH
export SDL_VIDEODRIVER=NDS
export NDS_DEBUG_LEVEL=ERROR
export HACKLIB=$HOME/hack/lib/libdtr.so
export LD_LIBRARY_PATH=$HOMR/hack/lib:/usr/local/lib:$LD_LIBRARY_PATH

sudo gamemode
#sv=`cat /proc/sys/vm/swappiness`
#echo 10 | sudo tee /proc/sys/vm/swappiness

cd $MYDIR
LD_PRELOAD=$HACKLIB ./drastic "$@"
sync

#echo $sv | sudo tee /proc/sys/vm/swappiness
