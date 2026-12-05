// LGPL-2.1 License
// (C) 2026 Steward Fu <steward.fu@gmail.com>

#ifndef __HOOK_H__
#define __HOOK_H__

#include "drastic.h"

#define MAX_STATE_SLOT      32
#define CODE_FAST_FORWARD   0x08006ad0
#define ALIGN_ADDR(addr)    ((void*)((size_t)(addr) & ~(page_size - 1)))

#define RESTORE_BUF_SIZE 16

typedef struct {
    void *menu;
    void *free;
    void *quit;
    void *malloc;
    void *realloc;
    void *screen_copy16;
    void *print_string;
    void *load_state_index;
    void *save_state_index;
    void *savestate_pre;
    void *savestate_post;
    void *update_screen;
    void *load_state;
    void *save_state;
    void *blit_screen_menu;
    void *initialize_backup;
    void *platform_get_input;
    void *set_screen_swap;
    void *set_screen_menu_on;
    void *set_screen_menu_off;
    void *set_screen_hires_mode;
    void *set_screen_orientation;
    void *set_screen_scale_factor;
    void *get_screen_ptr;
    void *spu_adpcm_decode_block;
    void *render_polygon_writeback_1x;
    void *render_scanline_palette_lookup_8bpp;
    void *render_polygon_setup_perspective_steps;
    void *initialize_spu_noise_table;
    void *initialize_rtc;
    void *initialize_translation_cache;
    void *puts;
    void *printf_chk;
    void *select_quit;
    void *config_setup_input_map;
    void *print_string_ext;
    void *nds_file_get_icon_data;
    void *audio_capture_flush;
    void *audio_synchronous_update;
    void *audio_buffer_force_feed;
    void *save_directory_config_file;
    uint8_t org_save_directory_config_file[RESTORE_BUF_SIZE];
} fun_t;

typedef struct {
    fun_t fun;

    system_struct *system;
    SDL_screen_struct *sdl;

    int use_mic;
    int use_hinge;
    uint8_t *mic_en;
    uint32_t *pcm_handle;
    uint32_t *fast_forward;
    uint32_t *capture_handle;
    uint32_t *adpcm_step_table;
    uint32_t *desmume_footer_str;
    uint32_t *adpcm_index_step_table;
} nds_hook;

typedef void (*nds_free)(void *);
typedef void (*nds_set_screen_swap)(uint32_t);
typedef void (*nds_set_screen_menu_on)(void);
typedef void (*nds_set_screen_menu_off)(void);
typedef void (*nds_set_screen_hires_mode)(uint32_t, uint32_t);
typedef void (*nds_set_screen_orientation)(uint32_t);
typedef void (*nds_set_screen_scale_factor)(uint32_t);
typedef void (*nds_quit)(void *);
typedef void (*nds_screen_copy16)(uint16_t *, uint32_t);
typedef void (*nds_spu_adpcm_decode_block)(struct spu_channel_struct *);
typedef void* (*nds_get_screen_ptr)(uint32_t);
typedef void* (*nds_realloc)(void *, size_t);
typedef void* (*nds_malloc)(size_t);
typedef int32_t (*nds_load_state_index)(void *, uint32_t, uint16_t *, uint16_t *, uint32_t);
typedef int32_t (*nds_save_state_index)(void *, uint32_t, uint16_t *, uint16_t *);
typedef int32_t (*nds_load_state)(void *, const char *, uint16_t *, uint16_t *, uint32_t);
typedef int32_t (*nds_save_state)(void *, const char *, char *, uint16_t *, uint16_t *);
typedef int (*nds_printf_chk)(int, const char *);
typedef int (*nds_puts)(const char *);
typedef void (*nds_select_quit)(void *, void *);
typedef void (*nds_config_setup_input_map)(void *);
typedef int32_t (*nds_file_get_icon_data)(char *, nds_icon_struct *);
typedef int32_t (*nds_save_directory_config_file)(void *, char *);

#ifdef __cplusplus
extern "C" {
#endif

int init_hook(const char *, size_t, const char *);
int quit_hook(void);
int quit_drastic(void);
int load_state(int slot);
int save_state(int slot);
int set_fast_forward(uint8_t v);
int unlock_area(const void *);
int toggle_micphone(void);
int add_prehook(void *, void *, uint8_t *);

#ifdef __cplusplus
}
#endif


#endif

