#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "pico/bootrom.h"
#include "pico/stdlib.h"
#include "pico/status_led.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"

#define DELAY 20
#define HALL_SENSOR_TOP_PIN         29
#define HALL_SENSOR_TOP_CHANNEL     3
#define HALL_SENSOR_RIGHT_PIN       28
#define HALL_SENSOR_RIGHT_CHANNEL   2

int get_hall_value(uint channel) {
    adc_select_input(channel);
    return adc_read() - 2100;
}

int main() {
    //initialize everything
    stdio_init_all();
    adc_init();
    adc_gpio_init(HALL_SENSOR_TOP_PIN);
    adc_gpio_init(HALL_SENSOR_RIGHT_PIN);
    status_led_init();

    while (true) {     
        static uint count = 0; // for debugging

        float angle = atanf((float)get_hall_value(HALL_SENSOR_RIGHT_CHANNEL) / (float)get_hall_value(HALL_SENSOR_TOP_CHANNEL));
        static float prev_angle = 0.0f; // initialized to zero only the first time becasue thatis how static variable work
        float angle_diff = angle - prev_angle;
        static int half_revolutions = 0; // Number of times the angle value has crossed from +-PI/2 to -+PI/2 (because of how arctans work)

        if (prev_angle < 0 != angle < 0 && fabsf(angle_diff) > 2.0f) { //fabsf --> abs(float)...2.0 is an arbitrary number less than PI
            half_revolutions = half_revolutions + (angle_diff < 0 ? 1 : -1);
            printf("HR: %d \n", half_revolutions);
        } 

        //float rotation = ((angle / M_PI_2) + (float)half_revolutions) / 2; //The net number of rotations the wheel has made. (2 rotations CCW => ~-2.0)
        float rotation = ((angle / M_PI_2) + 2.0f * (float)half_revolutions) / 4.0f; //The net number of rotations the wheel has made. (2 rotations CCW => ~-2.0)
        
        // ALWAYS-SENT PRINT STATEMENTS:
        if (count == 0) {
            printf("ROT %f \n", rotation);
        }

        prev_angle = angle;
        count = (count + 1) % 10; // for debugging

        // Blinking to make sure program is stil alive 🤩
        colored_status_led_set_on_with_color(
            PICO_COLORED_STATUS_LED_COLOR_FROM_WRGB(0, 0, MAX(get_hall_value(HALL_SENSOR_TOP_CHANNEL) / 100, 0), MAX(-get_hall_value(HALL_SENSOR_TOP_CHANNEL) / 100, 0))
        );
        sleep_ms(DELAY);
        colored_status_led_set_state(false);
        sleep_ms(2);

        if (getchar_timeout_us(0) == 'q') {
            reset_usb_boot(0, 0);
        }
    }
    status_led_deinit();
}
