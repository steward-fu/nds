#!/bin/sh
MYDIR=`dirname "$0"`

cd "$MYDIR"
export HOME=`pwd`
export PATH=$HOME:$PATH
export SDL_VIDEODRIVER=NDS
export NDS_DEBUG_LEVEL=ERROR
export HACKLIB=$HOME/hack/lib/libdtr.so
export LD_LIBRARY_PATH=$HOME/hack/lib:/usr/local/lib:$LD_LIBRARY_PATH

# libasound.so.2 (alsa/snd.c) sets up and restores the xt897 audio route
# itself; this only cleans up if drastic dies before snd_pcm_close() runs.
H2W=`cat /sys/class/switch/h2w/state 2>/dev/null`
cleanup() {
    command -v tinymix >/dev/null || return
    tinymix set "SLIMBUS_0_RX Audio Mixer MultiMedia5" 0
    if [ -n "$H2W" ] && [ "$H2W" != 0 ]; then
        tinymix set "RX1 MIX1 INP1" ZERO
        tinymix set "RX2 MIX1 INP1" ZERO
        tinymix set "HPHL DAC Switch" 0
        tinymix set "HPHL Volume" 12
        tinymix set "HPHR Volume" 12
        tinymix set "RX1 Digital Volume" 84
        tinymix set "RX2 Digital Volume" 84
        tinymix set "SLIM_0_RX Channels" One
    else
        tinymix set "RX3 MIX1 INP1" ZERO
        tinymix set "RX4 DSM MUX" CIC_OUT
        tinymix set "LINEOUT1 Volume" 0
        tinymix set "LINEOUT3 Volume" 0
        tinymix set "RX3 Digital Volume" 82
    fi
}
trap cleanup EXIT
trap 'exit 130' INT TERM

#sv=`cat /proc/sys/vm/swappiness`
#echo 10 | sudo tee /proc/sys/vm/swappiness

LD_PRELOAD=$HACKLIB ./drastic "$@"
sync

#echo $sv | sudo tee /proc/sys/vm/swappiness
