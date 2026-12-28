#pragma once
#include "protocol.h"
#include "esp_err.h"
#include <stdbool.h>

/*
 * Radio coordination over the existing framed UART links.
 * A board that is about to ask the LoRa module to transmit tells the other
 * ESP32 to pause its passive 2.4 GHz survey until the hold expires.
 * Stock LoRa firmware is not a participant and is not commanded by this module.
 * See firmware/COORDINATION.md.
 */

esp_err_t radio_coord_init(void);

/* Call on ESP32-S3 A immediately before writing a transmit request to the LoRa UART.
 * Pauses the local survey, notifies B and the Flipper, then waits a short settle. */
void radio_coord_before_lora_tx(void);

/* Call on ESP32-S3 A after the LoRa serial stream delivers traffic.
 * Best effort only: the radio event already happened, and a reply transmit may follow. */
void radio_coord_note_lora_serial(void);

/* Handle CMD_RADIO_HOLD / CMD_RADIO_RESUME. Returns true if the frame was consumed. */
bool radio_coord_on_frame(const proto_frame_t* f);
