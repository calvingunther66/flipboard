#pragma once
#include "protocol.h"
#include "esp_err.h"
#include <stdbool.h>

/*
 * Strictly PASSIVE 2.4 GHz Wi-Fi & BLE survey module.
 * Observes nearby APs (SSID, BSSID, channel, RSSI, security) and BLE
 * advertisements (address, RSSI, name). No packet injection, no deauth,
 * no beacon spam, no evil portal.
 */

typedef void (*rf_survey_line_cb_t)(const char* line);

esp_err_t rf_survey_init(rf_survey_line_cb_t on_result_line);
esp_err_t rf_survey_start(rf_scan_mode_t mode);
void rf_survey_stop(void);
rf_scan_mode_t rf_survey_get_mode(void);

/* Coordination pause: remember the requested scan mode, stop Wi-Fi and BLE
 * passive scanning, and restore that mode when the pause ends.
 * Does not stop BLE advertising or an existing phone connection. */
void rf_survey_set_coord_pause(bool paused);
bool rf_survey_coord_paused(void);
