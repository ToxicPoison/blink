#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "pico/bootrom.h"
#include "pico/stdlib.h"
#include "pico/status_led.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"
#include "bsp/board_api.h"
#include "tusb.h"
#include "usb_descriptors.h"

#define DELAY 20
#define HALL_SENSOR_TOP_PIN         29
#define HALL_SENSOR_TOP_CHANNEL     3
#define HALL_SENSOR_RIGHT_PIN       28
#define HALL_SENSOR_RIGHT_CHANNEL   2

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize) {
    (void) instance; (void) report_id; (void) report_type; (void) buffer; (void) bufsize;
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) {
    (void) instance; (void) report_id; (void) report_type; (void) buffer; (void) reqlen;
    return 0;
}

// rotation may be any number. e.g., 1.0 means rotated 360 deg to CW, -2.0 means rotated 720 degrees CCW.
static void hid_task(float rotation) {
    const uint32_t interval_ms = 20;
    static uint32_t start_ms = 0;
    if (board_millis() - start_ms < interval_ms) { return; }
    start_ms += interval_ms;
    if (tud_hid_ready()) {
        float angle_rad = rotation * 2.0f * (float)M_PI;
        int8_t x = (int8_t)(sinf(angle_rad) * 127.0f);
        int8_t y = (int8_t)(cosf(angle_rad) * -127.0f);
        // Report ID is 0 because we didn't use IDs in the descriptor
        tud_hid_gamepad_report(
            0, // u8 report_id
            x, // i8 x
            y, // i8 y
            0, // i8 z
            0, // i8 rz
            0, // i8 rx
            0, // i8 ry
            0, // u8 hat
            0  // u32 button mask
        );
    }
}

static int get_hall_value(uint channel) {
    adc_select_input(channel);
    return adc_read() - 2100;
}

int main() {
    //initialize everything
    board_init();
    adc_init();
    adc_gpio_init(HALL_SENSOR_TOP_PIN);
    adc_gpio_init(HALL_SENSOR_RIGHT_PIN);
    status_led_init();
    
    // init device stack on configured roothub port
    tud_init(BOARD_TUD_RHPORT);

    while (true) {
        static uint count = 0; // for debugging

        float angle = atanf((float)get_hall_value(HALL_SENSOR_RIGHT_CHANNEL) / (float)get_hall_value(HALL_SENSOR_TOP_CHANNEL));
        static float prev_angle = 0.0f; // initialized to zero only the first time becasue thatis how static variable work
        float angle_diff = angle - prev_angle;
        static int half_revolutions = 0; // Number of times the angle value has crossed from +-PI/2 to -+PI/2 (because of how arctans work)

        if (prev_angle < 0 != angle < 0 && fabsf(angle_diff) > 2.0f) { //fabsf --> abs(float)...2.0 is an arbitrary number less than PI
            half_revolutions = half_revolutions + (angle_diff < 0 ? 1 : -1);
        } 

        //float rotation = ((angle / M_PI_2) + (float)half_revolutions) / 2; //The net number of rotations the wheel has made. (2 rotations CCW => ~-2.0)
        float rotation = ((angle / M_PI_2) + 2.0f * (float)half_revolutions) / 4.0f; //The net number of rotations the wheel has made. (2 rotations CCW => ~-2.0)
        
        prev_angle = angle;
        static uint last_blinked_ms = 0;
        if (to_ms_since_boot(get_absolute_time()) - last_blinked_ms > 250)
        {
            if (!colored_status_led_get_state()) {
                colored_status_led_set_on_with_color(
                PICO_COLORED_STATUS_LED_COLOR_FROM_WRGB(0,0,15,0)
                );
            }
            else {
                colored_status_led_set_state(false);
            }
           
            last_blinked_ms = to_ms_since_boot(get_absolute_time());
        }
        // usb gamepad stuff
        tud_task();
        hid_task(rotation);
    }
    status_led_deinit();
}


