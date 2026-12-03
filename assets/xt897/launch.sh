#!/bin/sh
MYDIR=`dirname "$0"`

export HOME=$MYDIR
export PATH=$MYDIR:$PATH
export SDL_VIDEODRIVER=NDS
export LD_LIBRARY_PATH=hack/lib:/usr/local/lib:$LD_LIBRARY_PATH

sudo gamemode
#sv=`cat /proc/sys/vm/swappiness`
#echo 10 | sudo tee /proc/sys/vm/swappiness

cd $MYDIR
./drastic "$@"
sync

#echo $sv | sudo tee /proc/sys/vm/swappiness
