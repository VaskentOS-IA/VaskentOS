/* VaskentOS v2.2.0 - cursor.c */
#include <gui/cursor/cursor.h>
#include <drivers/screen/fb.h>
#include <drivers/mouse/mouse.h>

#define CURSOR_W 12
#define CURSOR_H 19
#define CURSOR_COLOR       0x00FFFFFF
#define CURSOR_CLICK_COLOR 0x0000FF00

static const uint8_t cursor_shape[CURSOR_H][CURSOR_W] = {
    {1,0,0,0,0,0,0,0,0,0,0,0},
    {1,1,0,0,0,0,0,0,0,0,0,0},
    {1,0,1,0,0,0,0,0,0,0,0,0},
    {1,0,0,1,0,0,0,0,0,0,0,0},
    {1,0,0,0,1,0,0,0,0,0,0,0},
    {1,0,0,0,0,1,0,0,0,0,0,0},
    {1,0,0,0,0,0,1,0,0,0,0,0},
    {1,0,0,0,0,0,0,1,0,0,0,0},
    {1,0,0,0,0,0,0,0,1,0,0,0},
    {1,0,0,0,0,0,0,0,0,1,0,0},
    {1,0,0,0,0,0,0,0,0,0,1,0},
    {1,1,1,1,1,1,1,1,1,1,1,0},
    {0,0,0,0,0,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,1,0,0,0,0,0},
    {0,0,0,0,0,0,1,0,0,0,0,0},
    {0,0,0,0,0,0,1,0,0,0,0,0},
    {0,0,0,0,0,0,1,0,0,0,0,0},
    {0,0,0,0,0,0,1,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,0,0,0,0}
};

static int32_t cursor_x = 0, cursor_y = 0;
static int32_t last_x = 0, last_y = 0;
static uint8_t visible = 0;
static uint8_t last_left = 0;
static uint32_t saved_background[CURSOR_H * CURSOR_W];

static void save_background(void) {
    for (int32_t y = 0; y < CURSOR_H; y++) {
        for (int32_t x = 0; x < CURSOR_W; x++) {
            saved_background[y * CURSOR_W + x] = fb_get_pixel(cursor_x + x, cursor_y + y);
        }
    }
}

static void restore_background(void) {
    if (!visible) return;
    for (int32_t y = 0; y < CURSOR_H; y++) {
        for (int32_t x = 0; x < CURSOR_W; x++) {
            put_pixel(last_x + x, last_y + y, saved_background[y * CURSOR_W + x]);
        }
    }
}

static void draw_cursor_at(uint32_t color) {
    for (int32_t y = 0; y < CURSOR_H; y++) {
        for (int32_t x = 0; x < CURSOR_W; x++) {
            if (cursor_shape[y][x]) {
                put_pixel(cursor_x + x, cursor_y + y, color);
            }
        }
    }
}

void cursor_init(void) {
    cursor_x = fb_get_width() / 2;
    cursor_y = fb_get_height() / 2;
    last_x = cursor_x;
    last_y = cursor_y;
    visible = 0;
    last_left = 0;
}

void cursor_draw(void) {
    uint8_t left_pressed = mouse_left();
    uint32_t color = left_pressed ? CURSOR_CLICK_COLOR : CURSOR_COLOR;

    if (visible && cursor_x == last_x && cursor_y == last_y && left_pressed == last_left) {
        return;
    }

    fb_reset_clip_rect();
    restore_background();
    save_background();
    draw_cursor_at(color);

    last_x = cursor_x;
    last_y = cursor_y;
    last_left = left_pressed;
    visible = 1;
}

void cursor_invalidate(void) {
    if (visible) {
        fb_reset_clip_rect();
        restore_background();
        visible = 0;
    }
}

void cursor_set_position(int32_t x, int32_t y) {
    int32_t max_x = (int32_t)fb_get_width() - CURSOR_W;
    int32_t max_y = (int32_t)fb_get_height() - CURSOR_H;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x > max_x) x = max_x;
    if (y > max_y) y = max_y;
    cursor_x = x;
    cursor_y = y;
}

int32_t cursor_get_x(void) { return cursor_x; }
int32_t cursor_get_y(void) { return cursor_y; }