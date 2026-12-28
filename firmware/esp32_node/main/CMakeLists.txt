set(node_srcs
    "main.c"
    "proto_uart.c"
    "lora_bridge.c"
    "rf_survey.c"
    "rf_tracker.c"
    "radio_coord.c"
    "ble_usb_bridge.c"
    "uart_ota.c"
)

# The active 2.4 GHz suite is opt-in. Off by default the attack object is excluded,
# so the shipped firmware is passive survey + LoRa only. See MARAUDER.md.
if(CONFIG_ENABLE_WIFI_ATTACK)
    list(APPEND node_srcs "wifi_attack.c")
endif()

idf_component_register(
    SRCS
        ${node_srcs}
    INCLUDE_DIRS
        "."
        "../../common"
    REQUIRES
        driver
        esp_wifi
        esp_event
        esp_netif
        nvs_flash
        bt
        app_update
        esp_timer
        esp_system
)
