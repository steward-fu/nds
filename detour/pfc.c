// LGPL-2.1 License
// (C) 2026 Steward Fu <steward.fu@gmail.com>

#define _GNU_SOURCE
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdbool.h>
#include <string.h>

uint32_t pfc_render_polygon_setup_perspective_steps = 0;
uint32_t pfc_render_scanline_palette_lookup_8bpp = 0;
uint32_t pfc_render_polygon_writeback_1x = 0;
uint32_t pfc_initialize_spu_noise_table = 0;
uint32_t pfc_initialize_rtc = 0;
uint32_t pfc_initialize_translation_cache = 0;

void print_pfc(void)
{
   printf("=== Profile Function Call ===\r\n");
    printf("0x%08x = render_polygon_setup_perspective_steps\r\n", pfc_render_polygon_setup_perspective_steps);
    printf("0x%08x = render_scanline_palette_lookup_8bpp\r\n", pfc_render_scanline_palette_lookup_8bpp);
    printf("0x%08x = render_polygon_writeback_1x\r\n", pfc_render_polygon_writeback_1x);
    printf("0x%08x = initialize_spu_noise_table\r\n", pfc_initialize_spu_noise_table);
    printf("0x%08x = initialize_rtc\r\n", pfc_initialize_rtc);
    printf("0x%08x = initialize_translation_cache\r\n", pfc_initialize_translation_cache);
}
