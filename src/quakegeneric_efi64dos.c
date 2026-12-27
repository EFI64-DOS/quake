/*
 * quakegeneric_efi64dos.c
 *
 * Because running 1993 Doom on a custom x86_64 OS wasn't irresponsible enough,
 * we are now feeding 1996 floating-point 3D polygons straight to the CPU.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>
#include <sys/unistd.h>

#include "quakegeneric.h"
#include "quakekeys.h"
#include "efi64dos.h"

#ifndef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC 1
#endif

static uint32_t pal32[256];
static uint32_t *rgb_buffer = NULL;
static int fb_x = 0;
static int fb_y = 0;
// VID_Init calls QG_Init after loading the base palette, but only
// forwards later palette changes to QG_SetPalette.
extern unsigned char *host_basepal;

/**
 * Center Quake's 320x240 viewport on the linear framebuffer and allocate
 * the 32-bit RGB staging buffer.
 */
void QG_Init(void) {
    uint32_t w = fb_width();
    uint32_t h = fb_height();

    if (w < QUAKEGENERIC_RES_X || h < QUAKEGENERIC_RES_Y) {
        exit(1);
    }

    rgb_buffer = (uint32_t *)malloc(QUAKEGENERIC_RES_X * QUAKEGENERIC_RES_Y * sizeof(uint32_t));
    if (!rgb_buffer) {
        exit(1);
    }

    QG_SetPalette(host_basepal);

    fb_x = (int)(w - QUAKEGENERIC_RES_X) / 2;
    fb_y = (int)(h - QUAKEGENERIC_RES_Y) / 2;
}

/**
 * Convert Quake's 256-color RGB palette into 32-bit 0x00RRGGBB entries.
 */
void QG_SetPalette(unsigned char palette[768]) {
    for (int i = 0; i < 256; i++) {
        uint32_t r = palette[i * 3 + 0];
        uint32_t g = palette[i * 3 + 1];
        uint32_t b = palette[i * 3 + 2];
        pal32[i] = (r << 16) | (g << 8) | b;
    }
}

/**
 * Expand 8-bit indexed pixels into 32-bit RGB and blit to the display.
 */
void QG_DrawFrame(void *pixels) {
    const uint8_t *src = pixels;
    const int count = QUAKEGENERIC_RES_X * QUAKEGENERIC_RES_Y;

    for (int i = 0; i < count; i++) {
        rgb_buffer[i] = pal32[src[i]];
    }

    fb_blit(fb_x, fb_y, QUAKEGENERIC_RES_X, QUAKEGENERIC_RES_Y, rgb_buffer);
}

static uint8_t QuakeKey(uint8_t key) {
    static const uint8_t special[256] = {
        [KBD_BACKSPACE] = K_BACKSPACE,
        [KBD_UP] = K_UPARROW, [KBD_DOWN] = K_DOWNARROW,
        [KBD_LEFT] = K_LEFTARROW, [KBD_RIGHT] = K_RIGHTARROW,
        [KBD_LSHIFT] = K_SHIFT, [KBD_RSHIFT] = K_SHIFT,
        [KBD_LCTRL] = K_CTRL, [KBD_RCTRL] = K_CTRL,
        [KBD_LALT] = K_ALT, [KBD_RALT] = K_ALT,
        [KBD_HOME] = K_HOME, [KBD_END] = K_END,
        [KBD_PAGE_UP] = K_PGUP, [KBD_PAGE_DOWN] = K_PGDN,
        [KBD_INSERT] = K_INS, [KBD_DELETE] = K_DEL,
        [KBD_PAUSE] = K_PAUSE, [KBD_KP_ENTER] = K_ENTER,
        [KBD_KP_PLUS] = '+', [KBD_KP_MINUS] = '-',
        [KBD_KP_MULTIPLY] = '*', [KBD_KP_DIVIDE] = '/', [KBD_KP_DOT] = '.'
    };
    if (key >= KBD_F1 && key <= KBD_F12) return K_F1 + key - KBD_F1;
    if (key >= KBD_KP0 && key <= KBD_KP9) return '0' + key - KBD_KP0;
    if (special[key]) return special[key];
    return key < 128 ? key : 0;
}

// IN_Commands drains this queue before each frame can reach VID_Update.
int QG_GetKey(int *down, int *key) {
    static uint8_t held[256];
    KbdEvent event;
    while (kbd_poll_event(&event) == 1) {
        uint8_t mapped = QuakeKey(event.key);
        if (!mapped) continue;
        // Both sides of a modifier map to one Quake key.
        if (event.pressed) {
            if (held[mapped]++ != 0) continue;
        } else {
            if (!held[mapped] || --held[mapped] != 0) continue;
        }
        *down = event.pressed;
        *key = mapped;
        return 1;
    }
    return 0;
}

void QG_GetMouseMove(int *x, int *y) {
    *x = 0;
    *y = 0;
}

void QG_GetJoyAxes(float *axes) {
    for (int i = 0; i < QUAKEGENERIC_JOY_MAX_AXES; ++i) axes[i] = 0.0f;
}

/**
 * Clean up and hand the screen back to the DOS prompt.
 */
void QG_Quit(void) {
    if (rgb_buffer) {
        free(rgb_buffer);
        rgb_buffer = NULL;
    }
    fb_clear(0);
    exit(0);
}

static double GetTimeSeconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {
    QG_Create(argc, argv);
    double oldtime = GetTimeSeconds();

    while (1) {
        double newtime = GetTimeSeconds();
        double dt = newtime - oldtime;

        if (dt > 0.001) {
            oldtime = newtime;
            QG_Tick(dt);
        } else {
            usleep(1000);
        }
    }
    return 0;
}
