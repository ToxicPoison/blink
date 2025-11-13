#include <stdio.h>
#include "pico/stdlib.h"
#include "pico/status_led.h"
#include "hardware/gpio.h"
#include "hardware/adc.h"

#define DELAY 150
#define HALL_SENSOR_TOP_PIN         29
#define HALL_SENSOR_TOP_CHANNEL     3
#define HALL_SENSOR_RIGHT_PIN       28
#define HALL_SENSOR_RIGHT_CHANNEL   2

int get_hall_value(uint channel) {
    adc_select_input(channel);
    return adc_read();
}

int main() {
    //initialize everything
    stdio_init_all();
    adc_init();
    adc_gpio_init(HALL_SENSOR_TOP_PIN);
    adc_gpio_init(HALL_SENSOR_RIGHT_PIN);
    status_led_init();

    while (true) { 
        printf("%d \n", get_hall_value(HALL_SENSOR_TOP_CHANNEL));

        // Blinking to make sure program is stil alive 🤩
        colored_status_led_set_on_with_color(
            PICO_COLORED_STATUS_LED_COLOR_FROM_WRGB(0, 0, 15, 0)
        );
        sleep_ms(DELAY);
        colored_status_led_set_state(false);
        sleep_ms(DELAY);
    }
    status_led_deinit();
}
