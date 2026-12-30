// LGPL-2.1 License
// (C) 2026 Steward Fu <steward.fu@gmail.com>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <dirent.h>
#include <linux/input.h>
#include <dlfcn.h>

#ifndef RTLD_DEFAULT
#define RTLD_DEFAULT ((void *)0)   // glibc value, hidden without _GNU_SOURCE
#endif

#if defined(UT)
#include "unity_fixture.h"
#endif

#include "../../SDL_internal.h"
#include "../../events/SDL_events_c.h"
#include "../../core/linux/SDL_evdev.h"
#include "../../thread/SDL_systhread.h"

#include "common.h"
#include "nds_video.h"
#include "nds_event.h"

nds_event myevent = { 0 };

#if defined(XT897) || defined(UT)
static touch_data_t tp[10] = { 0 };
#endif

extern nds_hook myhook;
extern nds_video myvideo;
extern nds_config myconfig;

static const SDL_Scancode nds_key_code[] = {
    SDLK_UP,            // UP
    SDLK_DOWN,          // DOWN
    SDLK_LEFT,          // LEFT
    SDLK_RIGHT,         // RIGHT
    SDLK_RETURN,        // A
    SDLK_ESCAPE,        // B
    SDLK_LSHIFT,        // X
    SDLK_LALT,          // Y
    SDLK_PAGEUP,        // L1
    SDLK_PAGEDOWN,      // R1
    SDLK_TAB,           // L2
    SDLK_BACKSPACE,     // R2
    SDLK_RCTRL,         // SELECT
    SDLK_RETURN,        // START
    SDLK_0,             // SAVE
    SDLK_1,             // LOAD
    SDLK_2,             // FAST
    SDLK_3,             // EXIT
    SDLK_4,             // SWAP
    SDLK_5,             // MENU
    SDLK_HOME,          // ONION
};

#if defined(UT)
TEST_GROUP(sdl2_event);

TEST_SETUP(sdl2_event)
{
}

TEST_TEAR_DOWN(sdl2_event)
{
}
#endif

static int limit_touch_axis(void)
{
    int r = 0;

    trace("call %s()\n", __func__);

    if (myevent.touch.x < 0) {
        r = 1;
        myevent.touch.x = 0;
    }

    if (myevent.touch.x >= myevent.touch.max_x) {
        r = 1;
        myevent.touch.x = myevent.touch.max_x;
    }

    if (myevent.touch.y < 0) {
        r = 1;
        myevent.touch.y = 0;
    }

    if (myevent.touch.y > myevent.touch.max_y) {
        r = 1;
        myevent.touch.y = myevent.touch.max_y;
    }

    return r;
}

#if defined(UT)
TEST(sdl2_event, limit_touch_axis)
{
    myevent.touch.x = -10;
    TEST_ASSERT_EQUAL_INT(1, limit_touch_axis());
    TEST_ASSERT_EQUAL_INT(0, myevent.touch.x);

    myevent.touch.x = 10000;
    myevent.touch.max_x = 256;
    TEST_ASSERT_EQUAL_INT(1, limit_touch_axis());
    TEST_ASSERT_EQUAL_INT(myevent.touch.max_x, myevent.touch.x);
}
#endif

static int is_book_mode(void)
{
    trace("call %s()\n", __func__);

    if ((myconfig.layout.mode.sel == LAYOUT_MODE_B0) ||
        (myconfig.layout.mode.sel == LAYOUT_MODE_B1) ||
        (myconfig.layout.mode.sel == LAYOUT_MODE_B2) ||
        (myconfig.layout.mode.sel == LAYOUT_MODE_B3))
    {
        return 1;
    }

    return 0;
}

#if defined(UT)
TEST(sdl2_event, is_book_mode)
{
    myconfig.layout.mode.sel = LAYOUT_MODE_B0;
    TEST_ASSERT_EQUAL_INT(1, is_book_mode());

    myconfig.layout.mode.sel = LAYOUT_MODE_N0;
    TEST_ASSERT_EQUAL_INT(0, is_book_mode());
}
#endif

static int inc_touch_axis(int type)
{
    float move = 0.0;
    float v = 100000.0 / ((float)myconfig.pen.speed / 10.0);

    trace("call %s(type=%d)\n", __func__, type);

    if (myevent.touch.slow_down) {
        v *= 2;
    }

    move = 250000.0 / v;
    if (move <= 0.0) {
        move = 1.0;
    }
    return (int)(1.0 * move);
}

#if defined(UT)
TEST(sdl2_event, inc_touch_axis)
{
    TEST_ASSERT_EQUAL_INT(1, !!inc_touch_axis(0));
}
#endif

static int release_key(void)
{
    int cc = 0;

    trace("call %s()\n", __func__);

    for (cc = 0; cc <= KEY_BIT_LAST; cc++) {
        if (myevent.keypad.cur_bits & 1) {
#if !defined(UT)
            SDL_SendKeyboardKey(SDL_RELEASED, SDL_GetScancodeFromKey(nds_key_code[cc]));
#endif
        }
        myevent.keypad.cur_bits >>= 1;
    }
    myevent.input.touch_status = 0;
    myevent.input.button_status = 0;

    return 0;
}

#if defined(UT)
TEST(sdl2_event, release_key)
{
    myevent.keypad.cur_bits = (1 << KEY_BIT_A);
    TEST_ASSERT_EQUAL_INT(0, release_key());
    TEST_ASSERT_EQUAL_INT(0, myevent.keypad.cur_bits);
}
#endif

static int hit_hotkey(uint32_t bit)
{
    int r = 0;
    uint32_t mask = 0;

    trace("call %s(bit=%d)\n", __func__, bit);

    mask = 1 << bit;
    mask |= (1 << ((myconfig.hotkey == HOTKEY_BIND_SELECT) ? KEY_BIT_SELECT : KEY_BIT_MENU));
    r = (myevent.keypad.cur_bits ^ mask) ? 0 : 1;

    trace("bit=%d, r=%d\n", bit, r);

    return r;
}

#if defined(UT)
TEST(sdl2_event, hit_hotkey)
{
    myconfig.hotkey = HOTKEY_BIND_SELECT;
    myevent.keypad.cur_bits = (1 << KEY_BIT_SELECT) | (1 << KEY_BIT_A);
    TEST_ASSERT_EQUAL_INT(1, hit_hotkey(KEY_BIT_A));
}
#endif

static int set_key_bit(uint32_t bit, int val)
{
    trace("call %s(bit=%d, val=%d, cur_bits=0x%04x)\n", __func__, bit, val, myevent.keypad.cur_bits);

    if (val) {
        if (myconfig.hotkey == HOTKEY_BIND_SELECT) {
            if (bit == KEY_BIT_SELECT) {
                myevent.keypad.cur_bits = 0;
            }
        }
        else {
            if (bit == KEY_BIT_MENU) {
                myevent.keypad.cur_bits = 0;
            }
        }

        myevent.keypad.cur_bits |= (1 << bit);
    }
    else {
        myevent.keypad.cur_bits &= ~(1 << bit);
    }

    trace("cur_bits=0x%04x\n", myevent.keypad.cur_bits);
    return 0;
}

#if defined(UT)
TEST(sdl2_event, set_key_bit)
{
    myevent.keypad.cur_bits = 0;
    TEST_ASSERT_EQUAL_INT(0, set_key_bit(KEY_BIT_UP, 1));
    TEST_ASSERT_EQUAL_INT((1 << KEY_BIT_UP), myevent.keypad.cur_bits);

    TEST_ASSERT_EQUAL_INT(0, set_key_bit(KEY_BIT_UP, 0));
    TEST_ASSERT_EQUAL_INT((0 << KEY_BIT_UP), myevent.keypad.cur_bits);
}
#endif

static int enter_sdl2_menu(sdl2_menu_type_t t)
{
    trace("call %s(t=%d)\n", __func__, t);

    if (myvideo.menu.sdl2.enable == 0) {
        myvideo.menu.sdl2.type = t;
        myvideo.menu.sdl2.enable = 1;
        usleep(100000);

#if !defined(UT)
        handle_sdl2_menu(-1);
#endif

        myevent.keypad.pre_bits = myevent.keypad.cur_bits = 0;
    }

    return 0;
}

#if defined(UT)
TEST(sdl2_event, enter_sdl2_menu)
{
    myevent.keypad.pre_bits = 1;
    myevent.keypad.cur_bits = 1;
    myvideo.menu.sdl2.enable = 0;

    TEST_ASSERT_EQUAL_INT(0, enter_sdl2_menu(0));
    TEST_ASSERT_EQUAL_INT(1, myvideo.menu.sdl2.enable);
    TEST_ASSERT_EQUAL_INT(0, myevent.keypad.pre_bits);
    TEST_ASSERT_EQUAL_INT(0, myevent.keypad.cur_bits);
}
#endif

static int find_next_available_bg(void)
{
    int cc = 0;
    int mode = myconfig.layout.mode.sel;
    int next = (myconfig.layout.bg.sel + 1) % MAX_LAYOUT_BG_FILE;

    trace("call %s()\n", __func__);

    trace("next=%d\n", next);
    for (cc = next; cc < MAX_LAYOUT_BG_FILE; cc++) {
        if (myvideo.layout.mode[mode].bg[cc].path[0]) {
            trace("next available=%d\n", cc);
            return cc;
        }
    }

    trace("used black bg\n");
    return MAX_LAYOUT_BG_FILE - 1;
}

#if defined(UT)
TEST(sdl2_event, find_next_available_bg)
{
    TEST_ASSERT_EQUAL_INT(MAX_LAYOUT_BG_FILE - 1, find_next_available_bg());
}
#endif

static int handle_hotkey(void)
{
    int check_hotkey = 0;

    trace("call %s()\n", __func__);

    check_hotkey = 1;
    if (myvideo.menu.sdl2.enable || myvideo.menu.drastic.enable) {
        check_hotkey = 0;
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_UP)) {
        toggle_micphone();
        set_key_bit(KEY_BIT_UP, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_DOWN)) {
        myhook.use_hinge ^= 1;
        set_key_bit(KEY_BIT_HINGE, myhook.use_hinge);
        set_key_bit(KEY_BIT_DOWN, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_LEFT)) {
        if (myconfig.layout.mode.sel > 0) {
            myconfig.layout.mode.sel -= 1;
        }
        set_key_bit(KEY_BIT_LEFT, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_RIGHT)) {
        if (myconfig.layout.mode.sel < myvideo.layout.max_mode) {
            myconfig.layout.mode.sel += 1;
        }
        set_key_bit(KEY_BIT_RIGHT, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_A)) {
        if (myevent.mode == NDS_KEY_MODE) {
            uint32_t tmp = myconfig.layout.mode.alt;
            myconfig.layout.mode.alt = myconfig.layout.mode.sel;
            myconfig.layout.mode.sel = tmp;
        }
        set_key_bit(KEY_BIT_A, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_B)) {
        myconfig.filter = (myconfig.filter == FILTER_PIXEL) ? FILTER_BLUR : FILTER_PIXEL;
        set_key_bit(KEY_BIT_B, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_X)) {
        //enter_sdl2_menu(MENU_TYPE_SHOW_HOTKEY);
        set_key_bit(KEY_BIT_X, 0);
    }

    if (hit_hotkey(KEY_BIT_Y)) {
        if (check_hotkey) {
            if (myevent.mode == NDS_KEY_MODE) {
                if ((myconfig.layout.mode.sel != LAYOUT_MODE_N0) &&
                    (myconfig.layout.mode.sel != LAYOUT_MODE_N1) &&
                    (myconfig.layout.mode.sel != LAYOUT_MODE_N3))
                {
                    myconfig.layout.bg.sel = find_next_available_bg();
                }
            }
            else {
                myconfig.pen.sel+= 1;
                if (myconfig.pen.sel >= myconfig.pen.max) {
                    myconfig.pen.sel = 0;
                }
                load_touch_pen();
            }
        }
        else {
            myconfig.menu.sel += 1;
            if (myconfig.menu.sel >= myconfig.menu.max) {
                myconfig.menu.sel = 0;
            }
            load_menu_res();

            if (myvideo.menu.drastic.enable) {
                SDL_SendKeyboardKey(SDL_PRESSED, SDLK_e);
                usleep(100000);
                SDL_SendKeyboardKey(SDL_RELEASED, SDLK_e);
            }
        }
        set_key_bit(KEY_BIT_Y, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_START)) {
        if (myvideo.menu.sdl2.enable == 0) {
            enter_sdl2_menu(MENU_TYPE_SDL2);
        }
        set_key_bit(KEY_BIT_START, 0);
    }

    if (myconfig.hotkey == HOTKEY_BIND_SELECT) {
        if (check_hotkey && hit_hotkey(KEY_BIT_MENU)) {
            set_key_bit(KEY_BIT_DRASTIC, 1);
            set_key_bit(KEY_BIT_MENU, 0);
        }
    }
    else {
        if (check_hotkey && hit_hotkey(KEY_BIT_SELECT)) {
            set_key_bit(KEY_BIT_DRASTIC, 1);
            set_key_bit(KEY_BIT_SELECT, 0);
        }
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_R1)) {
        static int pre_fast = 0;

        if (pre_fast != myconfig.fast_forward) {
            pre_fast = myconfig.fast_forward;
            set_fast_forward(myconfig.fast_forward);
        }
        set_key_bit(KEY_BIT_FAST, 1);
        set_key_bit(KEY_BIT_R1, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_L1)) {
        set_key_bit(KEY_BIT_QUIT, 1);
        set_key_bit(KEY_BIT_L1, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_R2)) {
        set_key_bit(KEY_BIT_LOAD, 1);
        set_key_bit(KEY_BIT_R2, 0);
    }

    if (check_hotkey && hit_hotkey(KEY_BIT_L2)) {
        set_key_bit(KEY_BIT_SAVE, 1);
        set_key_bit(KEY_BIT_L2, 0);
    }
    else if (myevent.keypad.cur_bits & (1 << KEY_BIT_L2)) {
        if ((myvideo.menu.sdl2.enable == 0) && (myvideo.menu.drastic.enable == 0)) {
            myevent.mode = (myevent.mode == NDS_KEY_MODE) ? NDS_TOUCH_MODE : NDS_KEY_MODE;
            set_key_bit(KEY_BIT_L2, 0);

            if (myevent.mode == NDS_TOUCH_MODE) {
                release_key();
            }
            myevent.touch.slow_down = 0;
        }
    }

    return 0;
}

#if defined(UT)
TEST(sdl2_event, handle_hotkey)
{
    TEST_ASSERT_EQUAL_INT(0, handle_hotkey());
}
#endif

/*
 * Volume keys: the codec volume is handled by our libasound.so.2
 * (alsa/xt897_ctl.c), looked up at run time so SDL2 does not link to it.
 */
static void change_volume(int delta)
{
    static int (*fn)(int) = NULL;

    if (fn == NULL) {
        fn = (int (*)(int))dlsym(RTLD_DEFAULT, "xt897_volume_change");
    }
    if (fn) {
        fn(delta);
    }
    else {
        error("xt897_volume_change() not found\n");
    }
}

static int update_key_bit(uint32_t c, uint32_t v)
{
    trace("call %s(c=%d, v=%d)\n", __func__, c, v);

    if (c == myevent.keypad.up) {
        trace("set KEY_BIT_UP\n");
        set_key_bit(KEY_BIT_UP, v);
    }
    if (c == myevent.keypad.down) {
        trace("set KEY_BIT_DOWN\n");
        set_key_bit(KEY_BIT_DOWN, v);
    }
    if (c == myevent.keypad.left) {
        trace("set KEY_BIT_LEFT\n");
        set_key_bit(KEY_BIT_LEFT, v);
    }
    if (c == myevent.keypad.right) {
        trace("set KEY_BIT_RIGHT\n");
        set_key_bit(KEY_BIT_RIGHT, v);
    }
    if (c == myevent.keypad.a) {
        trace("set KEY_BIT_A\n");
        set_key_bit(KEY_BIT_A, v);
    }
    if (c == myevent.keypad.b) {
        trace("set KEY_BIT_B\n");
        set_key_bit(KEY_BIT_B, v);
    }
    if (c == myevent.keypad.x) {
        trace("set KEY_BIT_X\n");
        set_key_bit(KEY_BIT_X, v);
    }
    if (c == myevent.keypad.y) {
        trace("set KEY_BIT_Y\n");
        set_key_bit(KEY_BIT_Y, v);
    }
    if (c == myevent.keypad.l1) {
        trace("set KEY_BIT_L1\n");
        set_key_bit(KEY_BIT_L1, v);
    }
    if (c == myevent.keypad.r1) {
        trace("set KEY_BIT_R1\n");
        set_key_bit(KEY_BIT_R1, v);
    }
    if (c == myevent.keypad.l2) {
        trace("set KEY_BIT_L2\n");
        set_key_bit(KEY_BIT_L2, v);
    }
    if (c == myevent.keypad.r2) {
        trace("set KEY_BIT_R2\n");
        set_key_bit(KEY_BIT_R2, v);
    }
    if (c == myevent.keypad.select) {
        trace("set KEY_BIT_SELECT\n");
        set_key_bit(KEY_BIT_SELECT, v);
    }
    if (c == myevent.keypad.start) {
        trace("set KEY_BIT_START\n");
        set_key_bit(KEY_BIT_START, v);
    }
    if (c == myevent.keypad.menu) {
        trace("set KEY_BIT_MENU\n");
        set_key_bit(KEY_BIT_MENU, v);
    }
    if (c == myevent.keypad.save) {
        trace("set KEY_BIT_SAVE\n");
        set_key_bit(KEY_BIT_SAVE, v);
    }
    if (c == myevent.keypad.load) {
        trace("set KEY_BIT_LOAD\n");
        set_key_bit(KEY_BIT_LOAD, v);
    }
    if (c == myevent.keypad.fast) {
        trace("set KEY_BIT_FAST\n");
        set_key_bit(KEY_BIT_FAST, v);
    }
    if (c == myevent.keypad.exit) {
        trace("set KEY_BIT_QUIT\n");
        set_key_bit(KEY_BIT_QUIT, v);
    }
    if (c == myevent.keypad.t3d) {
        trace("set KEY_BIT_3D\n");
        set_key_bit(KEY_BIT_3D, v);
    }

#if defined(MINI) || defined(XT897) || defined(UT)
    if (c == myevent.keypad.power) {
        trace("set KEY_BIT_QUIT\n");
        set_key_bit(KEY_BIT_QUIT, v);
    }

    if ((c == DEV_KEY_CODE_VOL_ADD) || (c == DEV_KEY_CODE_VOL_DEC)) {
        if (v) {
            change_volume((c == DEV_KEY_CODE_VOL_ADD) ? DEV_VOL_STEP : -DEV_VOL_STEP);
        }
    }
#endif

    return 0;
}

#if defined(UT)
TEST(sdl2_event, update_key_bit)
{
    myevent.keypad.cur_bits = 0;
    myevent.keypad.up = DEV_KEY_CODE_UP;
    TEST_ASSERT_EQUAL_INT(0, update_key_bit(DEV_KEY_CODE_UP, 1));
    TEST_ASSERT_EQUAL_INT((1 << KEY_BIT_UP), myevent.keypad.cur_bits);
    TEST_ASSERT_EQUAL_INT(0, update_key_bit(DEV_KEY_CODE_UP, 0));
    TEST_ASSERT_EQUAL_INT((0 << KEY_BIT_UP), myevent.keypad.cur_bits);
}
#endif

static int get_input_key_code(int fd, struct input_event *e)
{
    trace("call %s(fd=%d, event=%p)\n", __func__, fd, e);

    if (fd < 0) {
        error("invalid handle\n");
        return -1;
    }

    if (!e) {
        error("invalid parameter\n");
        return -1;
    }

#if defined(UT)
    return 0;
#endif

    if (read(fd, e, sizeof(struct input_event)) > 0) {
        if ((e->type == EV_KEY) && (e->value != 2)) {
            trace("got input event\n");
            return 1;
        }
    }

    return 0;
}

#if defined(UT)
TEST(sdl2_event, get_input_key_code)
{
    TEST_ASSERT_EQUAL_INT(-1, get_input_key_code(-1, NULL));
    TEST_ASSERT_EQUAL_INT(0, get_input_key_code(0xdead, (void *)0xdead));
}
#endif

static int update_latest_keypad_value(void)
{
    trace("call %s()\n", __func__);

    if ((myvideo.menu.sdl2.enable == 0) && (myvideo.menu.drastic.enable == 0) && myconfig.key_rotate) {
        if (myconfig.key_rotate == 1) {
            myevent.keypad.up = DEV_KEY_CODE_LEFT;
            myevent.keypad.down = DEV_KEY_CODE_RIGHT;
            myevent.keypad.left = DEV_KEY_CODE_DOWN;
            myevent.keypad.right = DEV_KEY_CODE_UP;

            myevent.keypad.a = DEV_KEY_CODE_X;
            myevent.keypad.b = DEV_KEY_CODE_A;
            myevent.keypad.x = DEV_KEY_CODE_Y;
            myevent.keypad.y = DEV_KEY_CODE_B;
        }
        else {
            myevent.keypad.up = DEV_KEY_CODE_RIGHT;
            myevent.keypad.down = DEV_KEY_CODE_LEFT;
            myevent.keypad.left = DEV_KEY_CODE_UP;
            myevent.keypad.right = DEV_KEY_CODE_DOWN;

            myevent.keypad.a = DEV_KEY_CODE_B;
            myevent.keypad.b = DEV_KEY_CODE_Y;
            myevent.keypad.x = DEV_KEY_CODE_A;
            myevent.keypad.y = DEV_KEY_CODE_X;
        }
    }
    else {
        myevent.keypad.up = DEV_KEY_CODE_UP;
        myevent.keypad.down = DEV_KEY_CODE_DOWN;
        myevent.keypad.left = DEV_KEY_CODE_LEFT;
        myevent.keypad.right = DEV_KEY_CODE_RIGHT;

        myevent.keypad.a = DEV_KEY_CODE_A;
        myevent.keypad.b = DEV_KEY_CODE_B;
        myevent.keypad.x = DEV_KEY_CODE_X;
        myevent.keypad.y = DEV_KEY_CODE_Y;
    }

    if (myconfig.swap_l1_l2) {
        myevent.keypad.l1 = DEV_KEY_CODE_L2;
        myevent.keypad.l2 = DEV_KEY_CODE_L1;
    }
    else {
        myevent.keypad.l1 = DEV_KEY_CODE_L1;
        myevent.keypad.l2 = DEV_KEY_CODE_L2;
    }

    if (myconfig.swap_r1_r2) {
        myevent.keypad.r1 = DEV_KEY_CODE_R2;
        myevent.keypad.r2 = DEV_KEY_CODE_R1;
    }
    else {
        myevent.keypad.r1 = DEV_KEY_CODE_R1;
        myevent.keypad.r2 = DEV_KEY_CODE_R2;
    }

    return 0;
}

#if defined(UT)
TEST(sdl2_event, update_latest_keypad_value)
{
    myevent.keypad.up = 0;
    TEST_ASSERT_EQUAL_INT(0, update_latest_keypad_value());
    TEST_ASSERT_EQUAL_INT(DEV_KEY_CODE_UP, myevent.keypad.up);

    myconfig.swap_l1_l2 = 1;
    TEST_ASSERT_EQUAL_INT(0, update_latest_keypad_value());
    TEST_ASSERT_EQUAL_INT(DEV_KEY_CODE_L2, myevent.keypad.l1);

    myconfig.key_rotate = 1;
    myvideo.menu.sdl2.enable = 0;
    myvideo.menu.drastic.enable = 0;
    TEST_ASSERT_EQUAL_INT(0, update_latest_keypad_value());
    TEST_ASSERT_EQUAL_INT(DEV_KEY_CODE_LEFT, myevent.keypad.up);
}
#endif

static int send_touch_axis(void)
{
#if !defined(UT)
    int x = 0;
    int y = 0;

#endif

    trace("call %s()\n", __func__);

#if !defined(UT)
    x = (myevent.touch.x * 160) / myevent.touch.max_x;
    y = (myevent.touch.y * 120) / myevent.touch.max_y;

    SDL_SendMouseMotion(myvideo.win, 0, 0, x + 80, y + myhook.sdl->swap_screens ? 120 : 0);
#endif

    return 0;
}

#if defined(UT)
TEST(sdl2_event, send_touch_axis)
{
    TEST_ASSERT_EQUAL_INT(0, send_touch_axis());
}
#endif

#if defined(XT897) || defined(UT)
int handle_touch_event(int fd)
{
    static int tp_id = 0;
    static int tp_valid = 0;
    struct input_event ev = { 0 };

    const int screen_w = WL_WIN_H;
    const int screen_h = WL_WIN_W;

    float tp_max_x = 1000.0;
    float tp_max_y = 1000.0;

    trace("call %s(fd=%d)\n", __func__, fd);

    if (fd < 0) {
        error("invalid parameter\n");
        return -1;
    }

    if (read(fd, &ev, sizeof(struct input_event)) <= 0) {
        return 0;
    }

    trace("touch, type:%d, code:0x%x, value:%d\n", ev.type, ev.code, ev.value);
    if (ev.type == EV_ABS) {
        if (ev.code == ABS_MT_TRACKING_ID) {
            tp_valid = 1;
            tp_id = ev.value;
        }
        else if (ev.code == ABS_MT_POSITION_X) {
            tp_valid = 1;
            tp[tp_id].y = screen_h - (((float)ev.value / tp_max_y) * screen_h);
        }
        else if (ev.code == ABS_MT_POSITION_Y) {
            tp_valid = 1;
            tp[tp_id].x = ((float)ev.value / tp_max_x) * screen_w;
        }
        else if (ev.code == ABS_MT_PRESSURE) {
            tp_valid = 1;
            tp[tp_id].pressure = ev.value;
        }
    }
    else if (ev.type == EV_SYN) {
        if ((ev.code == ABS_Z) && (ev.value == 0)) {
            if (tp_valid) {
                int x = 0;
                int y = 0;
                int lcd = 0;
                int update = 0;

                tp_valid = 0;
                trace(
                    "touch id=%d, x=%d, y=%d, pressure=%d\n",
                    tp_id,
                    tp[tp_id].x,
                    tp[tp_id].y,
                    tp[tp_id].pressure
                );

                switch (myconfig.layout.mode.sel) {
                case LAYOUT_MODE_N0:
                case LAYOUT_MODE_N1:
                case LAYOUT_MODE_N2:
                case LAYOUT_MODE_N3:
                case LAYOUT_MODE_N4:
                    if (myhook.sdl->swap_screens != 0) {
                        break;
                    }

                    lcd = 1;
                    update = 1;
                    break;
                default:
                    update = 1;
                    lcd = !myhook.sdl->swap_screens;
                    break;
                }

                if (update) {

                    switch (myconfig.layout.mode.sel) {
                    case LAYOUT_MODE_B0:
                    case LAYOUT_MODE_B2:
                        x = tp[tp_id].x -
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].x;
                        x = ((float)x /
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].h) * NDS_H;

                        y = tp[tp_id].y -
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].y;
                        y = ((float)y /
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].w) * NDS_W;

                        myevent.touch.x = (NDS_H - y) + 60;
                        myevent.touch.y = x;
                        break;
                    case LAYOUT_MODE_B1:
                    case LAYOUT_MODE_B3:
                        x = tp[tp_id].x -
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].x;
                        x = ((float)x /
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].h) * NDS_H;

                        y = tp[tp_id].y -
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].y;
                        y = ((float)y /
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].w) * NDS_W;

                        myevent.touch.x = y;
                        myevent.touch.y = (NDS_W - x) - 60;
                        break;
                    default:
                        x = tp[tp_id].x -
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].x;
                        x = ((float)x /
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].w) * NDS_W;

                        y = tp[tp_id].y -
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].y;
                        y = ((float)y /
                            myvideo.layout.mode[myconfig.layout.mode.sel].screen[lcd].h) * NDS_H;

                        myevent.touch.x = x;
                        myevent.touch.y = y;
                        break;
                    }
                    myevent.input.touch_status = tp[tp_id].pressure * 100;
                    limit_touch_axis();

                    trace("send touch event, x=%d, y=%d, pressure=%d\n",
                        myevent.touch.x,
                        myevent.touch.y,
                        myevent.input.touch_status
                    );
                }
            }
            else {
                myevent.input.touch_status = 0;
            }
        }
    }

    return 0;
}

#if defined(UT)
TEST(sdl2_event, handle_touch_event)
{
}
#endif
#endif

int input_handler(void *data)
{
    int rk = 0;
    int rj = 0;
    int sleep_us = 10000;
    struct input_event ev = {{ 0 }};

    trace("call %s()\n", __func__);

#if !defined(UT)
    myevent.fd = open(INPUT_DEV, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (myevent.fd < 0) {
        error("failed to open \"%s\"\n", INPUT_DEV);
        exit(-1);
    }
#endif

#if defined(XT897)
    sleep_us = 100;
    myevent.tp_fd = open(TOUCH_DEV, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    myevent.pwr_fd = open(POWER_DEV, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
#endif

#if defined(UT)
    myevent.thread.running = 0;
#else
    myevent.thread.running = 1;

    myevent.sem = SDL_CreateSemaphore(1);
    if(myevent.sem == NULL) {
        error("failed to create semaphore\n");
        exit(-1);
    }
#endif

    while (myevent.thread.running) {
        update_latest_keypad_value();

        SDL_SemWait(myevent.sem);

        memset(&ev, 0, sizeof(ev));

        rk = get_input_key_code(myevent.fd, &ev);
        if (rk > 0) {
            trace("code=%d, value=%d\n", ev.code, ev.value);
            update_key_bit(ev.code, ev.value);
        }

        if ((rk > 0) || (rj > 0)) {
            handle_hotkey();
        }

#if defined(XT897)
        rk = get_input_key_code(myevent.pwr_fd, &ev);
        if (rk > 0) {
            trace("code=%d, value=%d\n", ev.code, ev.value);
            update_key_bit(ev.code, ev.value);
        }

        handle_touch_event(myevent.tp_fd);
#endif

        SDL_SemPost(myevent.sem);

        usleep(sleep_us);
    }
    
    return 0;
}

#if defined(UT)
TEST(sdl2_event, input_handler)
{
    TEST_ASSERT_EQUAL_INT(0, input_handler(NULL));
}
#endif

void init_event(void)
{
    trace("call %s()\n", __func__);

    memset(&myevent, 0, sizeof(myevent));

    myevent.mode = NDS_KEY_MODE;
    myevent.touch.max_x = NDS_W;
    myevent.touch.max_y = NDS_H;
    myevent.touch.x = myevent.touch.max_x >> 1;
    myevent.touch.y = myevent.touch.max_y >> 1;

    myevent.keypad.up = DEV_KEY_CODE_UP;
    myevent.keypad.down = DEV_KEY_CODE_DOWN;
    myevent.keypad.left = DEV_KEY_CODE_LEFT;
    myevent.keypad.right = DEV_KEY_CODE_RIGHT;
    myevent.keypad.a = DEV_KEY_CODE_A;
    myevent.keypad.b = DEV_KEY_CODE_B;
    myevent.keypad.x = DEV_KEY_CODE_X;
    myevent.keypad.y = DEV_KEY_CODE_Y;
    myevent.keypad.l1 = DEV_KEY_CODE_L1;
    myevent.keypad.r1 = DEV_KEY_CODE_R1;
    myevent.keypad.l2 = DEV_KEY_CODE_L2;
    myevent.keypad.r2 = DEV_KEY_CODE_R2;
    myevent.keypad.select = DEV_KEY_CODE_SELECT;
    myevent.keypad.start = DEV_KEY_CODE_START;
    myevent.keypad.menu = DEV_KEY_CODE_MENU;
    myevent.keypad.power = DEV_KEY_CODE_POWER;

    myevent.keypad.save = -1;
    myevent.keypad.load = -1;
    myevent.keypad.fast = -1;
    myevent.keypad.exit = -1;

#if defined(XT897) || defined(UT)
    myevent.keypad.save = DEV_KEY_CODE_SAVE;
    myevent.keypad.load = DEV_KEY_CODE_LOAD;
    myevent.keypad.fast = DEV_KEY_CODE_FAST;
    myevent.keypad.exit = DEV_KEY_CODE_EXIT;
    myevent.keypad.t3d = DEV_KEY_CODE_3D;
#endif

    myevent.thread.id = SDL_CreateThreadInternal(input_handler, "NDS Input Handler", 4096, NULL);
    if (myevent.thread.id == NULL) {
        error("failed to create thread for input handler\n");
        exit(-1);
    }
}

#if defined(UT)
TEST(sdl2_event, init_event)
{
    init_event();
    TEST_ASSERT_EQUAL_INT(NDS_KEY_MODE, myevent.mode);
    TEST_ASSERT_NOT_NULL(myevent.thread.id);
    TEST_ASSERT_EQUAL_INT(DEV_KEY_CODE_SAVE, myevent.keypad.save);
}
#endif

void quit_event(void)
{
    trace("call %s()\n", __func__);

    myevent.thread.running = 0;
    trace("wait for input handler complete...\n");
    if (myevent.thread.id) {
        SDL_WaitThread(myevent.thread.id, NULL);
    }
    trace("completed\n");

    if (myevent.sem) {
        SDL_DestroySemaphore(myevent.sem);
    }

    if(myevent.fd > 0) {
        close(myevent.fd);
        myevent.fd = -1;
    }

#if defined(XT897)
    if (myevent.tp_fd > 0) {
        close(myevent.tp_fd);
        myevent.tp_fd = -1;
    }

    if (myevent.pwr_fd > 0) {
        close(myevent.pwr_fd);
        myevent.pwr_fd = -1;
    }
#endif
}

#if defined(UT)
TEST(sdl2_event, quit_event)
{
    myevent.thread.running = 1;
    quit_event();
    TEST_ASSERT_EQUAL_INT(0, myevent.thread.running);
}
#endif

static int send_key_to_menu(void)
{
    int cc = 0;
    uint32_t bit = 0;
    uint32_t changed = myevent.keypad.pre_bits ^ myevent.keypad.cur_bits;

    trace("call %s()\n", __func__);

    for (cc = 0; cc <= KEY_BIT_LAST; cc++) {
        bit = 1 << cc;

        if (changed & bit) {
            if ((myevent.keypad.cur_bits & bit) == 0) {
#if !defined(UT)
                handle_sdl2_menu(cc);
#endif
            }
        }
    }
    myevent.keypad.pre_bits = myevent.keypad.cur_bits;

    return 0;
}

#if defined(UT)
TEST(sdl2_event, send_key_to_menu)
{
    myevent.keypad.pre_bits = 0;
    myevent.keypad.cur_bits = (1 << KEY_BIT_A);
    TEST_ASSERT_EQUAL_INT(0, send_key_to_menu());
    TEST_ASSERT_EQUAL_INT(myevent.keypad.pre_bits, myevent.keypad.cur_bits);
}
#endif

static int update_raw_input_statue(uint32_t kbit, int val)
{
    uint32_t b = 0;

    trace("call %s(kbit=%d, val=%d)\n", __func__, kbit, val);

    switch (kbit) {
    case KEY_BIT_UP:        b = NDS_KEY_BIT_UP;     break;
    case KEY_BIT_DOWN:      b = NDS_KEY_BIT_DOWN;   break;
    case KEY_BIT_LEFT:      b = NDS_KEY_BIT_LEFT;   break;
    case KEY_BIT_RIGHT:     b = NDS_KEY_BIT_RIGHT;  break;
    case KEY_BIT_A:         b = NDS_KEY_BIT_A;      break;
    case KEY_BIT_B:         b = NDS_KEY_BIT_B;      break;
    case KEY_BIT_X:         b = NDS_KEY_BIT_X;      break;
    case KEY_BIT_Y:         b = NDS_KEY_BIT_Y;      break;
    case KEY_BIT_L1:        b = NDS_KEY_BIT_L;      break;
    case KEY_BIT_R1:        b = NDS_KEY_BIT_R;      break;
    case KEY_BIT_R2:        b = NDS_KEY_BIT_SWAP;   break;
    case KEY_BIT_SELECT:    b = NDS_KEY_BIT_SELECT; break;
    case KEY_BIT_START:     b = NDS_KEY_BIT_START;  break;
    case KEY_BIT_SWAP:      b = NDS_KEY_BIT_SWAP;   break;
    case KEY_BIT_DRASTIC:   b = NDS_KEY_BIT_MENU;   break;
    case KEY_BIT_QUIT:      b = NDS_KEY_BIT_QUIT;   break;
    case KEY_BIT_SAVE:      b = NDS_KEY_BIT_SAVE;   break;
    case KEY_BIT_LOAD:      b = NDS_KEY_BIT_LOAD;   break;
    case KEY_BIT_FAST:      b = NDS_KEY_BIT_FAST;   break;
    case KEY_BIT_HINGE:     b = NDS_KEY_BIT_HINGE;  break;
    case KEY_BIT_3D:
        if (val) {
            myvideo.toggle_3d = 1;
        }
        return 0;
    default:                                        return 0;
    }

    if (val) {
        myevent.input.button_status |= b;
    }
    else {
        myevent.input.button_status &= ~b;
    }

    return 0;
}

#if defined(UT)
TEST(sdl2_event, update_raw_input_statue)
{
    myevent.input.button_status = 0;
    TEST_ASSERT_EQUAL_INT(0, update_raw_input_statue(KEY_BIT_UP, 1));
    TEST_ASSERT_EQUAL_INT(NDS_KEY_BIT_UP, myevent.input.button_status);
    TEST_ASSERT_EQUAL_INT(0, update_raw_input_statue(KEY_BIT_UP, 0));
    TEST_ASSERT_EQUAL_INT(0, myevent.input.button_status);
}
#endif

static int send_key_event(int raw_event)
{
    int cc = 0;
    int pressed = 0;
    uint32_t bit = 0;
    uint32_t changed = myevent.keypad.pre_bits ^ myevent.keypad.cur_bits;

    trace("call %s(raw_event=%d)\n", __func__, raw_event);

    for (cc=0; cc<=KEY_BIT_LAST; cc++) {
        bit = 1 << cc;
        pressed = !!(myevent.keypad.cur_bits & bit);

        if ((myconfig.hotkey == HOTKEY_BIND_MENU) && (cc == KEY_BIT_MENU)) {
            continue;
        }

        if (changed & bit) {
            if (raw_event) {
                trace("input bit=0x%x, pressed=%d\n", cc, pressed);
                update_raw_input_statue(cc, pressed);
            }
            else {
                trace("send code[%d]=0x%04x, pressed=%d\n", cc, nds_key_code[cc], pressed);

#if !defined(UT)
                SDL_SendKeyboardKey(
                    pressed ? SDL_PRESSED : SDL_RELEASED,
                    SDL_GetScancodeFromKey(nds_key_code[cc])
                );
#endif
            }
        }
    }

    if (myevent.keypad.pre_bits & (1 << KEY_BIT_SAVE)) {
        myvideo.lcd.status |= NDS_STATE_SAVE;
        set_key_bit(KEY_BIT_SAVE, 0);
        update_raw_input_statue(KEY_BIT_SAVE, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_LOAD)) {
        myvideo.lcd.status |= NDS_STATE_LOAD;
        set_key_bit(KEY_BIT_LOAD, 0);
        update_raw_input_statue(KEY_BIT_LOAD, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_FAST)) {
        myvideo.lcd.status ^= NDS_STATE_FAST;
        set_key_bit(KEY_BIT_FAST, 0);
        update_raw_input_statue(KEY_BIT_FAST, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_DRASTIC)) {
        set_key_bit(KEY_BIT_DRASTIC, 0);
        update_raw_input_statue(KEY_BIT_DRASTIC, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_SWAP)) {
        set_key_bit(KEY_BIT_SWAP, 0);
        update_raw_input_statue(KEY_BIT_SWAP, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_QUIT)) {
        release_key();
        update_raw_input_statue(KEY_BIT_QUIT, 0);
    }
    myevent.keypad.pre_bits = myevent.keypad.cur_bits;

    return 0;
}

#if defined(UT)
TEST(sdl2_event, send_key_event)
{
    myevent.keypad.pre_bits = 0;
    myevent.keypad.cur_bits = (1 << KEY_BIT_QUIT);
    TEST_ASSERT_EQUAL_INT(0, send_key_event(0));
    TEST_ASSERT_EQUAL_INT((1 << KEY_BIT_QUIT), myevent.keypad.cur_bits);
    TEST_ASSERT_EQUAL_INT((1 << KEY_BIT_QUIT), myevent.keypad.pre_bits);
}
#endif

static int update_touch_axis(void)
{
    int r = 0;

    trace("call %s()\n", __func__);

    if (is_book_mode() && (myconfig.key_rotate == 0)) {
        if (myevent.keypad.cur_bits & (1 << KEY_BIT_UP)) {
            r = 1;
            myevent.touch.x+= inc_touch_axis(1);
        }
        if (myevent.keypad.cur_bits & (1 << KEY_BIT_DOWN)) {
            r = 1;
            myevent.touch.x-= inc_touch_axis(1);
        }
        if (myevent.keypad.cur_bits & (1 << KEY_BIT_LEFT)) {
            r = 1;
            myevent.touch.y-= inc_touch_axis(0);
        }
        if (myevent.keypad.cur_bits & (1 << KEY_BIT_RIGHT)) {
            r = 1;
            myevent.touch.y+= inc_touch_axis(0);
        }
    }
    else {
        if (myevent.keypad.cur_bits & (1 << KEY_BIT_UP)) {
            r = 1;
            myevent.touch.y-= inc_touch_axis(1);
        }
        if (myevent.keypad.cur_bits & (1 << KEY_BIT_DOWN)) {
            r = 1;
            myevent.touch.y+= inc_touch_axis(1);
        }
        if (myevent.keypad.cur_bits & (1 << KEY_BIT_LEFT)) {
            r = 1;
            myevent.touch.x-= inc_touch_axis(0);
        }
        if (myevent.keypad.cur_bits & (1 << KEY_BIT_RIGHT)) {
            r = 1;
            myevent.touch.x+= inc_touch_axis(0);
        }
    }

    return r;
}

#if defined(UT)
TEST(sdl2_event, update_touch_axis)
{
    myevent.touch.x = 0;
    myevent.touch.y = 0;
    myevent.keypad.cur_bits = (1 << KEY_BIT_RIGHT);
    TEST_ASSERT_EQUAL_INT(1, update_touch_axis());
    TEST_ASSERT_EQUAL_INT(1, !!myevent.touch.x);
}
#endif

static int send_touch_key(int raw_event)
{
    uint32_t cc = 0;
    uint32_t bit = 0;
    uint32_t pressed = 0;
    uint32_t changed = myevent.keypad.pre_bits ^ myevent.keypad.cur_bits;

    trace("call %s(changed=0x%x)\n", __func__, changed);

    if (changed & (1 << KEY_BIT_A)) {
        pressed = !!(myevent.keypad.cur_bits & (1 << KEY_BIT_A));
        trace("send touch key (pressed=%d)\n", pressed);

        if (raw_event) {
            myevent.input.touch_status = pressed;
        }
        else {
#if !defined(UT)
            SDL_SendMouseButton(
                myvideo.win,
                0,
                pressed ? SDL_PRESSED : SDL_RELEASED,
                SDL_BUTTON_LEFT
            );
#endif
        }
    }

    for (cc = 0; cc <= KEY_BIT_LAST; cc++) {
        bit = 1 << cc;

        if ((cc == KEY_BIT_FAST) ||
            (cc == KEY_BIT_SAVE) ||
            (cc == KEY_BIT_LOAD) ||
            (cc == KEY_BIT_QUIT) ||
            (cc == KEY_BIT_HINGE))
        {
            if (changed & bit) {
                pressed = myevent.keypad.cur_bits & bit;

#if !defined(UT)
                SDL_SendKeyboardKey(
                    pressed ? SDL_PRESSED : SDL_RELEASED,
                    SDL_GetScancodeFromKey(nds_key_code[cc])
                );
#endif
            }
        }
        if (cc == KEY_BIT_R1) {
            if (changed & bit) {
                myevent.touch.slow_down = (myevent.keypad.cur_bits & bit) ? 1 : 0;
            }
        }
    }

    return 0;
}

#if defined(UT)
TEST(sdl2_event, send_touch_key)
{
    myevent.input.touch_status = 0;
    myevent.keypad.pre_bits = 0;
    myevent.keypad.cur_bits = (1 << KEY_BIT_A);
    TEST_ASSERT_EQUAL_INT(0, send_touch_key(1));
    TEST_ASSERT_EQUAL_INT(1, myevent.input.touch_status);
}
#endif

static int send_touch_event(int raw_event)
{
    int r = 0;

    trace("call %s()\n", __func__);

    if (myevent.keypad.pre_bits != myevent.keypad.cur_bits) {
        send_touch_key(raw_event);
    }

    r |= update_touch_axis();
    r |= limit_touch_axis();
    if (r) {
        send_touch_axis();
    }

    if (myevent.keypad.pre_bits & (1 << KEY_BIT_SAVE)) {
        set_key_bit(KEY_BIT_SAVE, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_LOAD)) {
        set_key_bit(KEY_BIT_LOAD, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_FAST)) {
        set_key_bit(KEY_BIT_FAST, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_SWAP)) {
        set_key_bit(KEY_BIT_SWAP, 0);
    }
    if (myevent.keypad.pre_bits & (1 << KEY_BIT_QUIT)) {
        release_key();
    }
    myevent.keypad.pre_bits = myevent.keypad.cur_bits;

    return 0;
}

#if defined(UT)
TEST(sdl2_event, send_touch_event)
{
    myevent.keypad.cur_bits = 0;
    myevent.keypad.pre_bits = (1 << KEY_BIT_QUIT);
    TEST_ASSERT_EQUAL_INT(0, send_touch_event(1));
    TEST_ASSERT_EQUAL_INT(0, myevent.keypad.pre_bits);
    TEST_ASSERT_EQUAL_INT(0, myevent.keypad.cur_bits);
}
#endif

void pump_event(_THIS)
{
    trace("call %s()\n", __func__);

#if !defined(UT)
    SDL_SemWait(myevent.sem);
#endif

    if (myvideo.menu.sdl2.enable) {
        send_key_to_menu();
    }
    else {
        if (myevent.mode == NDS_KEY_MODE) {
            if (myevent.keypad.pre_bits != myevent.keypad.cur_bits) {
                send_key_event(0);
            }
        }
        else if (myevent.mode == NDS_TOUCH_MODE) {
            send_touch_event(0);
        }
    }

#if !defined(UT)
    SDL_SemPost(myevent.sem);
#endif
}

#if defined(UT)
TEST(sdl2_event, pump_event)
{
    pump_event(NULL);
    TEST_PASS();
}
#endif

void prehook_platform_get_input(input_struct *input)
{
    static int pre_tp_x = 0;
    static int pre_tp_y = 0;
    static uint32_t pre_tp_bits = 0;
    static uint32_t pre_key_bits = 0;

    trace("call %s(input=%p)\n", __func__, input);

    if (myvideo.menu.sdl2.enable) {
        send_key_to_menu();
    }
    else {
        if (myevent.mode == NDS_KEY_MODE) {
            if (myevent.keypad.pre_bits != myevent.keypad.cur_bits) {
                send_key_event(1);
            }
        }
        else if (myevent.mode == NDS_TOUCH_MODE) {
            send_touch_event(1);
        }
    }

    if (pre_key_bits != myevent.input.button_status) {
        pre_key_bits = myevent.input.button_status;
        if (input) {
            input->button_status = myevent.input.button_status;
            trace("button_status=0x%x\n", input->button_status);
        }
        else {
            error("input is null\n");
        }
    }

    if ((pre_tp_bits != myevent.input.touch_status)  ||
        (pre_tp_x != myevent.touch.x) ||
        (pre_tp_y != myevent.touch.y))
    {
        pre_tp_x = myevent.touch.x;
        pre_tp_y = myevent.touch.y;
        pre_tp_bits = myevent.input.touch_status;

        if (input) {
            input->touch_x = myevent.touch.x;
            input->touch_y = myevent.touch.y;
            input->touch_status = myevent.input.touch_status;
            trace(
                "x=%d, y=%d, pressed%d\n",
                input->touch_x,
                input->touch_y,
                !!input->touch_status
            );
        }
        else {
            error("input is null\n");
        }
    }
}

#if defined(UT)
TEST(sdl2_event, prehook_platform_get_input)
{
    input_struct *in = malloc(sizeof(input_struct));

    TEST_ASSERT_NOT_NULL(in);
    prehook_platform_get_input(0);
    myevent.keypad.cur_bits = (1 << KEY_BIT_A);
    prehook_platform_get_input((uintptr_t)((uint8_t *)in - NDS_INPUT_OFFSET));
    TEST_ASSERT_EQUAL_INT(in->button_status, NDS_KEY_BIT_A);
    free(in);
}
#endif

