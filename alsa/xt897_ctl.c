// LGPL-2.1 License
// XT897 codec routing for the OSS (/dev/adsp, MultiMedia5) output.
// Kept apart from snd.c: <sound/asound.h> clashes with the alsa-lib headers.

#if defined(XT897)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sound/asound.h>

#include "snd.h"

#define error(...) fprintf(stderr, "[xt897] " __VA_ARGS__)

static int ctl_set(int fd, const char *name, const char *value)
{
    struct snd_ctl_elem_list list = { 0 };
    struct snd_ctl_elem_id *ids = NULL;
    struct snd_ctl_elem_info info = { 0 };
    struct snd_ctl_elem_value val = { 0 };
    unsigned int i = 0, numid = 0;
    long v = 0;

    if (ioctl(fd, SNDRV_CTL_IOCTL_ELEM_LIST, &list) < 0 || list.count == 0) {
        return -1;
    }
    ids = calloc(list.count, sizeof(*ids));
    if (ids == NULL) {
        return -1;
    }
    list.space = list.count;
    list.pids = ids;
    if (ioctl(fd, SNDRV_CTL_IOCTL_ELEM_LIST, &list) == 0) {
        for (i = 0; i < list.used; i++) {
            if (!strcmp((char *)ids[i].name, name)) {
                numid = ids[i].numid;
                break;
            }
        }
    }
    free(ids);
    if (numid == 0) {
        error("mixer control \"%s\" not found\n", name);
        return -1;
    }

    info.id.numid = numid;
    if (ioctl(fd, SNDRV_CTL_IOCTL_ELEM_INFO, &info) < 0) {
        return -1;
    }

    v = strtol(value, NULL, 0);
    if (info.type == SNDRV_CTL_ELEM_TYPE_ENUMERATED) {
        for (i = 0; i < info.value.enumerated.items; i++) {
            struct snd_ctl_elem_info ei = info;

            ei.value.enumerated.item = i;
            if ((ioctl(fd, SNDRV_CTL_IOCTL_ELEM_INFO, &ei) == 0) &&
                !strcmp(ei.value.enumerated.name, value))
            {
                v = i;
                break;
            }
        }
    }

    val.id.numid = numid;
    for (i = 0; i < info.count && i < 128; i++) {
        if (info.type == SNDRV_CTL_ELEM_TYPE_ENUMERATED) {
            val.value.enumerated.item[i] = (unsigned int)v;
        }
        else {
            val.value.integer.value[i] = v;
        }
    }
    return ioctl(fd, SNDRV_CTL_IOCTL_ELEM_WRITE, &val);
}

int xt897_is_headphone(void)
{
    char buf[8] = { 0 };
    int fd = open("/sys/class/switch/h2w/state", O_RDONLY);

    if (fd < 0) {
        return 0;
    }
    if (read(fd, buf, sizeof(buf) - 1) <= 0) {
        buf[0] = '0';
    }
    close(fd);
    return buf[0] != '0';
}

static int route_headphone = 0;

int xt897_route(int on, int headphone)
{
    char gain[8] = { 0 };
    char dig[8] = { 0 };
    int fd = open("/dev/snd/controlC0", O_RDWR);

    if (fd < 0) {
        error("failed to open /dev/snd/controlC0\n");
        return -1;
    }

    if (on) {
        route_headphone = headphone;
    }

    if (headphone) {
        snprintf(gain, sizeof(gain), "%d", on ? XT897_HP_GAIN : 12);
        snprintf(dig, sizeof(dig), "%d", on ? XT897_HP_DIG : 84);
        if (on) {
            ctl_set(fd, "SLIM_0_RX Channels", "Two");
        }
        ctl_set(fd, "SLIMBUS_0_RX Audio Mixer MultiMedia5", on ? "1" : "0");
        ctl_set(fd, "RX1 MIX1 INP1", on ? "RX1" : "ZERO");
        ctl_set(fd, "RX2 MIX1 INP1", on ? "RX2" : "ZERO");
        ctl_set(fd, "HPHL DAC Switch", on ? "1" : "0");
        ctl_set(fd, "HPHL Volume", gain);
        ctl_set(fd, "HPHR Volume", gain);
        ctl_set(fd, "RX1 Digital Volume", dig);
        ctl_set(fd, "RX2 Digital Volume", dig);
        if (!on) {
            ctl_set(fd, "SLIM_0_RX Channels", "One");
        }
    }
    else {
        snprintf(gain, sizeof(gain), "%d", on ? XT897_SPK_GAIN : 0);
        snprintf(dig, sizeof(dig), "%d", on ? XT897_SPK_DIG : 82);
        ctl_set(fd, "SLIMBUS_0_RX Audio Mixer MultiMedia5", on ? "1" : "0");
        ctl_set(fd, "RX3 MIX1 INP1", on ? "RX1" : "ZERO");
        ctl_set(fd, "RX4 DSM MUX", on ? "DSM_INV" : "CIC_OUT");
        ctl_set(fd, "LINEOUT1 Volume", gain);
        ctl_set(fd, "LINEOUT3 Volume", gain);
        ctl_set(fd, "RX3 Digital Volume", dig);
    }
    close(fd);

    error("xt897 %s route %s\n", headphone ? "headphone" : "speaker", on ? "on" : "off");
    return 0;
}
static unsigned int find_numid(int fd, const char *name)
{
    struct snd_ctl_elem_list list = { 0 };
    struct snd_ctl_elem_id *ids = NULL;
    unsigned int i = 0, numid = 0;

    if (ioctl(fd, SNDRV_CTL_IOCTL_ELEM_LIST, &list) < 0 || list.count == 0) {
        return 0;
    }
    ids = calloc(list.count, sizeof(*ids));
    if (ids == NULL) {
        return 0;
    }
    list.space = list.count;
    list.pids = ids;
    if (ioctl(fd, SNDRV_CTL_IOCTL_ELEM_LIST, &list) == 0) {
        for (i = 0; i < list.used; i++) {
            if (!strcmp((char *)ids[i].name, name)) {
                numid = ids[i].numid;
                break;
            }
        }
    }
    free(ids);
    return numid;
}

/*
 * Change the codec digital volume by delta (dB), clamped to 0..84 (84 = 0 dB).
 * Speaker: "RX3 Digital Volume", headphone: "RX1/RX2 Digital Volume",
 * following the route chosen by xt897_route(1, ...).
 * Returns the new value, or -1 on error.
 */
int xt897_volume_change(int delta)
{
    struct snd_ctl_elem_value val = { 0 };
    char buf[8] = { 0 };
    long v = 0;
    int fd = open("/dev/snd/controlC0", O_RDWR);
    const char *main_ctl = route_headphone ? "RX1 Digital Volume" : "RX3 Digital Volume";

    if (fd < 0) {
        return -1;
    }

    val.id.numid = find_numid(fd, main_ctl);
    if (!val.id.numid || ioctl(fd, SNDRV_CTL_IOCTL_ELEM_READ, &val) < 0) {
        close(fd);
        return -1;
    }

    v = val.value.integer.value[0] + delta;
    if (v < 0) {
        v = 0;
    }
    if (v > 84) {
        v = 84;
    }

    snprintf(buf, sizeof(buf), "%ld", v);
    ctl_set(fd, main_ctl, buf);
    if (route_headphone) {
        ctl_set(fd, "RX2 Digital Volume", buf);
    }
    close(fd);

    error("xt897 %s volume %ld (%+ld dB)\n", route_headphone ? "headphone" : "speaker", v, v - 84);
    return (int)v;
}

#endif
