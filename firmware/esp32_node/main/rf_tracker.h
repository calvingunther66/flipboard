#pragma once
#include "protocol.h"
#include "esp_err.h"
#include <stdbool.h>
#include <stdint.h>

/*
 * Passive 2.4 GHz TRACKER / LOCATOR. Strictly receive-only: promiscuous Wi-Fi
 * sniffing (no injection) and passive BLE scanning, to
 *   - discover APs / client stations / BLE devices so one can be picked, and
 *   - lock onto a chosen target and report live RSSI for direction finding
 *     ("warmer / colder" fox-hunting).
 * No frames are ever transmitted. No deauth, beacon spam, probe flood or
 * packet injection. See firmware/TRACKER.md.
 *
 * Mutually exclusive with the passive survey (both own the Wi-Fi radio): the
 * caller stops the survey before starting the tracker.
 */

/* Periodic locate reading for the current target (this board). */
typedef void (*rf_tracker_update_cb_t)(int8_t rssi, int8_t peak, uint8_t pps, uint16_t age_ms);
/* A discovered candidate during a FIND_* sweep. name may be "". */
typedef void (*rf_tracker_found_cb_t)(uint8_t kind, uint8_t channel, int8_t rssi,
                                      const uint8_t mac[6], const char* name);
/* Free-form status / channel-activity text line. */
typedef void (*rf_tracker_line_cb_t)(const char* line);

esp_err_t rf_tracker_init(rf_tracker_update_cb_t on_update,
                          rf_tracker_found_cb_t on_found,
                          rf_tracker_line_cb_t on_line);

/* Set the target to lock onto. kind is rf_track_kind_t; channel 1..14 (0 = any
 * for BLE). mac is 6 bytes, MSB-first as printed. */
esp_err_t rf_tracker_set_target(uint8_t kind, uint8_t channel, const uint8_t mac[6]);

/* Start a tracker mode (rf_track_mode_t). Stops any previous tracker mode. */
esp_err_t rf_tracker_start(uint8_t mode);

/* Stop the tracker, disable promiscuous mode and BLE scan, return to idle. */
void rf_tracker_stop(void);

bool rf_tracker_active(void);

/* Radio-coordination pause: suspend sniffing while a LoRa transmit settles,
 * then resume the same mode. */
void rf_tracker_set_coord_pause(bool paused);
