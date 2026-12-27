#include "uart_ota.h"
#include "proto_uart.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <string.h>
#include <stdio.h>

static const char* TAG = "uart_ota";

static bool s_active = false;
static esp_ota_handle_t s_ota_handle = 0;
static const esp_partition_t* s_update_part = NULL;
static uint32_t s_expected_size = 0;
static uint32_t s_expected_crc = 0;
static uint32_t s_written = 0;
static uint32_t s_running_crc = 0;

bool uart_ota_in_progress(void) { return s_active; }

void uart_ota_mark_valid(void) {
    const esp_partition_t* running = esp_ota_get_running_partition();
    esp_ota_img_states_t state;
    if (running && esp_ota_get_state_partition(running, &state) == ESP_OK) {
        if (state == ESP_OTA_IMG_PENDING_VERIFY) {
            esp_ota_mark_app_valid_cancel_rollback();
        }
    }
}

static void send_ota_ack(uint8_t dst, uint8_t seq, uint8_t status, uint32_t offset, const char* msg) {
    uint8_t payload[64];
    payload[0] = status;
    payload[1] = (uint8_t)(offset & 0xFF);
    payload[2] = (uint8_t)((offset >> 8) & 0xFF);
    payload[3] = (uint8_t)((offset >> 16) & 0xFF);
    payload[4] = (uint8_t)((offset >> 24) & 0xFF);
    size_t len = 5;
    if (msg) {
        size_t mlen = strlen(msg);
        if (mlen > sizeof(payload) - 5) mlen = sizeof(payload) - 5;
        memcpy(&payload[5], msg, mlen);
        len += mlen;
    }
    proto_uart_send_simple(dst, CMD_OTA_ACK, seq, payload, (uint16_t)len);
}

static void reboot_task(void* arg) {
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(350));
    esp_restart();
}

static uint32_t read_u32_le(const uint8_t* p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void uart_ota_handle_frame(const proto_frame_t* frame) {
    if (!frame) return;

    if (frame->cmd == CMD_OTA_BEGIN) {
        if (frame->len < 8) {
            send_ota_ack(frame->src, frame->seq, 1, 0, "bad begin len");
            return;
        }
        if (s_active) {
            esp_ota_abort(s_ota_handle);
            s_active = false;
        }
        s_expected_size = read_u32_le(&frame->payload[0]);
        s_expected_crc  = read_u32_le(&frame->payload[4]);
        s_update_part = esp_ota_get_next_update_partition(NULL);
        if (!s_update_part || s_expected_size == 0 || s_expected_size > s_update_part->size) {
            send_ota_ack(frame->src, frame->seq, 1, 0, "bad size/part");
            return;
        }
        esp_err_t err = esp_ota_begin(s_update_part, s_expected_size, &s_ota_handle);
        if (err != ESP_OK) {
            send_ota_ack(frame->src, frame->seq, 1, 0, esp_err_to_name(err));
            return;
        }
        s_active = true;
        s_written = 0;
        s_running_crc = 0;
        send_ota_ack(frame->src, frame->seq, 0, 0, "READY");
    } else if (frame->cmd == CMD_OTA_CHUNK) {
        if (!s_active || frame->len < 5) {
            send_ota_ack(frame->src, frame->seq, 1, s_written, "not active");
            return;
        }
        uint32_t offset = read_u32_le(&frame->payload[0]);
        if (offset != s_written) {
            send_ota_ack(frame->src, frame->seq, 1, s_written, "offset mismatch");
            return;
        }
        const uint8_t* data = &frame->payload[4];
        size_t dlen = frame->len - 4;
        esp_err_t err = esp_ota_write(s_ota_handle, data, dlen);
        if (err != ESP_OK) {
            esp_ota_abort(s_ota_handle);
            s_active = false;
            send_ota_ack(frame->src, frame->seq, 1, s_written, esp_err_to_name(err));
            return;
        }
        s_running_crc = proto_crc32_update(s_running_crc, data, dlen);
        s_written += (uint32_t)dlen;
        send_ota_ack(frame->src, frame->seq, 0, s_written, "OK");
    } else if (frame->cmd == CMD_OTA_END) {
        if (!s_active) {
            send_ota_ack(frame->src, frame->seq, 1, s_written, "not active");
            return;
        }
        if (s_written != s_expected_size) {
            esp_ota_abort(s_ota_handle);
            s_active = false;
            send_ota_ack(frame->src, frame->seq, 1, s_written, "size mismatch");
            return;
        }
        if (s_expected_crc != 0 && s_running_crc != s_expected_crc) {
            esp_ota_abort(s_ota_handle);
            s_active = false;
            send_ota_ack(frame->src, frame->seq, 1, s_written, "crc mismatch");
            return;
        }
        esp_err_t err = esp_ota_end(s_ota_handle);
        s_active = false;
        if (err != ESP_OK) {
            send_ota_ack(frame->src, frame->seq, 1, s_written, esp_err_to_name(err));
            return;
        }
        err = esp_ota_set_boot_partition(s_update_part);
        if (err != ESP_OK) {
            send_ota_ack(frame->src, frame->seq, 1, s_written, esp_err_to_name(err));
            return;
        }
        ESP_LOGI(TAG, "OTA complete (%lu bytes), rebooting", (unsigned long)s_written);
        send_ota_ack(frame->src, frame->seq, 0, s_written, "REBOOTING");
        xTaskCreate(reboot_task, "ota_reboot", 2048, NULL, 5, NULL);
    }
}
