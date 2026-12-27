#pragma once
#include "protocol.h"
#include "esp_err.h"

void uart_ota_mark_valid(void);
void uart_ota_handle_frame(const proto_frame_t* frame);
bool uart_ota_in_progress(void);
