// LGPL-2.1 License
// (C) 2026 Steward Fu <steward.fu@gmail.com>

#ifndef __SND_H__
#define __SND_H__

#define SND_FREQ            48000
#define SND_PERIOD          2048
#define SND_CHANNELS        2
#define SND_SAMPLES         4096
#define DEF_QUEUE_SIZE      (SND_SAMPLES * 128)
#define USE_CIRCLE_QUEUE    1

// XT897: OSS output through /dev/adsp (MultiMedia5, low latency)
#define XT897_OSS_DEV       "/dev/adsp"
#define XT897_OSS_FRAGMENT  0x0004000A      // 4 x 1024 bytes = 21.3 ms
#define XT897_OSS_CHUNK     4096            // bytes per write, 1024 frames = 21.3 ms
#define XT897_OSS_MAX_QUEUE 19200           // backlog above 100 ms is dropped ...
#define XT897_OSS_KEEP      9600            // ... down to 50 ms
#define XT897_SPK_GAIN      9               // LINEOUT1/3, 0..12
#define XT897_SPK_DIG       60              // RX3 digital, 0..124 (84 = 0 dB)
#define XT897_HP_GAIN       10              // HPHL/HPHR, 0..12
#define XT897_HP_DIG        60              // RX1/RX2 digital, 0..124 (84 = 0 dB)

#endif

