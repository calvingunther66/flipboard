#pragma once
#include "protocol.h"
#include "esp_err.h"
#include <stdint.h>
#include <stdbool.h>

/*
 * wifi_attack: a light active-2.4GHz suite for the ESP32-S3 node.
 *
 * Frame templates (deauth / probe-req / EAPOL-PMKID) and the raw-TX unlock
 * (overriding ieee80211_raw_frame_sanity_check) are adapted from ESP32 Marauder
 * by JustCallMeKoko (MIT). See firmware/vendor/ESP32Marauder/LICENSE and
 * firmware/MARAUDER.md.
 *
 * AUTHORIZED USE ONLY: transmit only against networks you own or are explicitly
 * authorized to test. Deauth/beacon/probe flooding is disruptive and may be
 * illegal against third-party networks.
 */

typedef void (*atk_event_cb_t)(const char* line);

esp_err_t wifi_attack_init(atk_event_cb_t cb);

/* Target list (selected APs). bssid is 6 bytes. */
void wifi_attack_clear_targets(void);
bool wifi_attack_add_target(uint8_t channel, const uint8_t bssid[6]);
uint8_t wifi_attack_target_count(void);

/* Start/stop. type is rf_attack_type_t; param is attack-specific (reserved). */
esp_err_t wifi_attack_start(rf_attack_type_t type, uint8_t param);
void wifi_attack_stop(void);
bool wifi_attack_active(void);
