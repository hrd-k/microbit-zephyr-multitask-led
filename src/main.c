/* Copyright (c) 2026 HARAKEN WORKS
 * SPDX-License-Identifier: MIT
 */
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/display/mb_display.h>
#include <zephyr/sys/atomic.h>

#define USE_MULTITASK 1  /* 0: one loop; 1: two threads */
#define BLINK_MS 500     /* LED on/off duration */
#define BUTTON_MS 10     /* button polling interval in multitask mode */

static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(DT_ALIAS(sw0), gpios);

/* Left and right LEDs are composed into a single image. */
static const struct mb_image pictures[] = {
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,0},
             {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {1,0,0,0,0},
             {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {0,0,0,0,1},
             {0,0,0,0,0}, {0,0,0,0,0}),
    MB_IMAGE({0,0,0,0,0}, {0,0,0,0,0}, {1,0,0,0,1},
             {0,0,0,0,0}, {0,0,0,0,0}),
};
static const struct mb_image error_picture =
    MB_IMAGE({1,0,0,0,1}, {0,1,0,1,0}, {0,0,1,0,0},
             {0,1,0,1,0}, {1,0,0,0,1});

#if USE_MULTITASK
/* Task 1: change only the blink state; never write the display here. */
static atomic_t blink_on = ATOMIC_INIT(0);

static void blink_task(void *a, void *b, void *c)
{
    ARG_UNUSED(a);
    ARG_UNUSED(b);
    ARG_UNUSED(c);
    while (1) {
        atomic_set(&blink_on, 1);
        k_msleep(BLINK_MS);
        atomic_set(&blink_on, 0);
        k_msleep(BLINK_MS);
    }
}
K_THREAD_DEFINE(blink_id, 1024, blink_task, NULL, NULL, NULL, 5, 0, 0);
#endif

/* Task 2: read button A and update the combined image.
 * In single-loop mode the same loop also handles blinking.
 */
int main(void)
{
    struct mb_display *display = mb_display_get();
    int previous = -1;
#if !USE_MULTITASK
    int left = 1;
#endif
    if (!gpio_is_ready_dt(&button) ||
        gpio_pin_configure_dt(&button, GPIO_INPUT) < 0) {
        mb_display_image(display, MB_DISPLAY_MODE_SINGLE,
                         SYS_FOREVER_MS, &error_picture, 1);
        return 0;
    }

    while (1) {
        int pressed = gpio_pin_get_dt(&button);
#if USE_MULTITASK
        int left = atomic_get(&blink_on) != 0;
#endif
        if (pressed < 0) {
            if (previous != -2) {
                mb_display_image(display, MB_DISPLAY_MODE_SINGLE,
                                 SYS_FOREVER_MS, &error_picture, 1);
                previous = -2;
            }
        } else {
            int next = left + 2 * (pressed != 0);
            if (next != previous) {
                mb_display_image(display, MB_DISPLAY_MODE_SINGLE,
                                 SYS_FOREVER_MS, &pictures[next], 1);
                previous = next;
            }
        }
#if USE_MULTITASK
        k_msleep(BUTTON_MS);
#else
        k_msleep(BLINK_MS);
        left = !left;
#endif
    }
}
