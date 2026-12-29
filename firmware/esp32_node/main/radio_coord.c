#include "radio_coord.h"
#include "board_pins.h"
#include "proto_uart.h"
#include "rf_survey.h"
#include "rf_tracker.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <string.h>

static const char* TAG = "radio_coord";

#define COORD_SETTLE_MS        40
#define COORD_LORA_TX_HOLD_MS  3000
#define COORD_LORA_RX_HOLD_MS  1000
#define COORD_MAX_HOLD_MS      8000

static volatile int64_t s_hold_until_us = 0;
static volatile bool s_paused = false;

static uint16_t clamp_hold(uint16_t ms) {
    if (ms == 0) ms = COORD_LORA_TX_HOLD_MS;
    if (ms > COORD_MAX_HOLD_MS) ms = COORD_MAX_HOLD_MS;
    return ms;
}

static void apply_pause(bool paused) {
    if (s_paused == paused) return;
    s_paused = paused;
    rf_survey_set_coord_pause(paused);
    rf_tracker_set_coord_pause(paused);
}

static void extend_hold(uint16_t hold_ms) {
    hold_ms = clamp_hold(hold_ms);
    int64_t until = esp_timer_get_time() + (int64_t)hold_ms * 1000;
    if (until > s_hold_until_us) s_hold_until_us = until;
    apply_pause(true);
}

#ifdef CONFIG_NODE_ROLE_A
static void send_hold(uint8_t action, uint16_t hold_ms, uint8_t flags) {
    uint8_t p[RADIO_HOLD_PAYLOAD_LEN];
    p[0] = THIS_NODE_ID;
    p[1] = action;
    p[2] = (uint8_t)(hold_ms & 0xFF);
    p[3] = (uint8_t)((hold_ms >> 8) & 0xFF);
    p[4] = flags;
    /* Only A originates holds: it pauses B and tells the Flipper. */
    proto_uart_send_simple(NODE_ESP32_B, CMD_RADIO_HOLD, 0, p, sizeof(p));
    proto_uart_send_simple(NODE_FLIPPER, CMD_RADIO_HOLD, 0, p, sizeof(p));
}

#endif

static void coord_timer_task(void* arg) {
    (void)arg;
    while (1) {
        if (s_paused) {
            int64_t now = esp_timer_get_time();
            if (now >= s_hold_until_us) {
                s_hold_until_us = 0;
                apply_pause(false);
                ESP_LOGI(TAG, "hold expired, passive survey restored if it was requested");
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

esp_err_t radio_coord_init(void) {
    BaseType_t ok = xTaskCreate(coord_timer_task, "radio_coord", 3072, NULL, 4, NULL);
    return ok == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

void radio_coord_before_lora_tx(void) {
#ifndef CONFIG_NODE_ROLE_A
    return;
#else
    extend_hold(COORD_LORA_TX_HOLD_MS);
    send_hold(RADIO_ACT_LORA_TX, COORD_LORA_TX_HOLD_MS, 0);
    vTaskDelay(pdMS_TO_TICKS(COORD_SETTLE_MS));
#endif
}

void radio_coord_note_lora_serial(void) {
#ifndef CONFIG_NODE_ROLE_A
    return;
#else
    extend_hold(COORD_LORA_RX_HOLD_MS);
    send_hold(RADIO_ACT_LORA_RX_SEEN, COORD_LORA_RX_HOLD_MS, RADIO_FLAG_BEST_EFFORT);
#endif
}

bool radio_coord_on_frame(const proto_frame_t* f) {
    if (!f) return false;
    if (f->cmd == CMD_RADIO_HOLD) {
        uint16_t hold_ms = COORD_LORA_TX_HOLD_MS;
        if (f->len >= 4) {
            hold_ms = (uint16_t)f->payload[2] | ((uint16_t)f->payload[3] << 8);
        }
        extend_hold(hold_ms);
        return true;
    }
    if (f->cmd == CMD_RADIO_RESUME) {
        s_hold_until_us = 0;
        apply_pause(false);
        return true;
    }
    return false;
}
