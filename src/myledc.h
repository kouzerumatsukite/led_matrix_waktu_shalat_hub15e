#include "driver/ledc.h"
#include "esp_err.h"
#include "esp_log.h"

#define LEDC_TIMER              LEDC_TIMER_1
#define LEDC_MODE               LEDC_LOW_SPEED_MODE
#define LEDC_OUTPUT_IO          (40) // Define the output GPIO
#define LEDC_CHANNEL            LEDC_CHANNEL_0
#define LEDC_DUTY_RES           LEDC_TIMER_7_BIT // Set duty resolution to 13 bits
#define LEDC_DUTY               (128) // Set duty to 50%. (2^13) / 2
#define LEDC_FREQUENCY          (320000) // Frequency in Hertz. Set output frequency at 5 kHz

void ledc_timer_init(void) {
    ledc_timer_config_t ledc_timer = {
        .speed_mode       = LEDC_MODE,
        .duty_resolution  = LEDC_DUTY_RES,
        .timer_num        = LEDC_TIMER,
        .freq_hz          = LEDC_FREQUENCY,
        .clk_cfg          = LEDC_AUTO_CLK
    };

    // Set configuration of timer0 for high speed channels
    esp_err_t ret = ledc_timer_config(&ledc_timer);
    if (ret != ESP_OK) {
        ESP_LOGE("LEDC", "Timer configuration failed: %s", esp_err_to_name(ret));
    }
}

void ledc_channel_init(void) {
    ledc_channel_config_t ledc_channel = {
        .gpio_num       = LEDC_OUTPUT_IO,
        .speed_mode     = LEDC_MODE,
        .channel        = LEDC_CHANNEL,
        .intr_type      = LEDC_INTR_FADE_END,
        .timer_sel      = LEDC_TIMER,
        .duty           = 0, // Set duty to 0%
        .hpoint         = 0
    };

    // Set LED Controller with previously prepared configuration
    esp_err_t ret = ledc_channel_config(&ledc_channel);
    if (ret != ESP_OK) {
        ESP_LOGE("LEDC", "Channel configuration failed: %s", esp_err_to_name(ret));
    }
}

void IRAM_ATTR ledc_duty(int duty, bool reset=false) {
    // Set duty to 50%
    esp_err_t ret = ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, duty);
    if (ret != ESP_OK) {
        ESP_LOGE("LEDC", "Set duty failed: %s", esp_err_to_name(ret));
    }

    // Update duty to apply the new value
    ret = ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
    if (ret != ESP_OK) {
        ESP_LOGE("LEDC", "Update duty failed: %s", esp_err_to_name(ret));
    }

    ret = ledc_timer_rst(LEDC_MODE, LEDC_TIMER);
    if (ret != ESP_OK) {
        ESP_LOGE("LEDC", "Timer Reset failed: %s", esp_err_to_name(ret));
    }
}

void ledc_init(void) {
    // Configure LEDC timer
    ledc_timer_init();

    // Configure LEDC channel
    ledc_channel_init();

    // Start LEDC
    ledc_duty(LEDC_DUTY);

    // Add your application code here
}