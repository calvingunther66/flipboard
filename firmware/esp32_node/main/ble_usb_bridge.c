#include "ble_usb_bridge.h"
#include "board_pins.h"
#include "driver/usb_serial_jtag.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include <string.h>
#include <stdio.h>

static const char* TAG = "ble_usb";
static client_line_cb_t s_line_cb = NULL;
static ble_passive_adv_cb_t s_adv_cb = NULL;
static bool s_ble_synced = false;
static bool s_ble_scan_want = false;
static uint8_t s_own_addr_type = BLE_OWN_ADDR_PUBLIC;
static uint16_t s_conn_handle = BLE_HS_CONN_HANDLE_NONE;
static uint16_t s_nus_tx_val_handle = 0;
static bool s_nus_notify_enabled = false;

/* Nordic UART Service (NUS) 128-bit UUIDs (little-endian byte order) */
static const ble_uuid128_t s_nus_svc_uuid =
    BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0,
                     0x93, 0xf3, 0xa3, 0xb5, 0x01, 0x00, 0x40, 0x6e);
static const ble_uuid128_t s_nus_rx_uuid =
    BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0,
                     0x93, 0xf3, 0xa3, 0xb5, 0x02, 0x00, 0x40, 0x6e);
static const ble_uuid128_t s_nus_tx_uuid =
    BLE_UUID128_INIT(0x9e, 0xca, 0xdc, 0x24, 0x0e, 0xe5, 0xa9, 0xe0,
                     0x93, 0xf3, 0xa3, 0xb5, 0x03, 0x00, 0x40, 0x6e);

static void ble_start_advertising(void);
static int ble_gap_event_cb(struct ble_gap_event* event, void* arg);

static int nus_gatt_access_cb(uint16_t conn_handle, uint16_t attr_handle,
                              struct ble_gatt_access_ctxt* ctxt, void* arg) {
    (void)conn_handle;
    (void)attr_handle;
    (void)arg;
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        char buf[240];
        uint16_t om_len = OS_MBUF_PKTLEN(ctxt->om);
        if (om_len >= sizeof(buf)) om_len = sizeof(buf) - 1;
        uint16_t copied = 0;
        ble_hs_mbuf_to_flat(ctxt->om, buf, om_len, &copied);
        buf[copied] = '\0';
        /* Strip trailing CR/LF */
        while (copied > 0 && (buf[copied - 1] == '\r' || buf[copied - 1] == '\n')) {
            buf[--copied] = '\0';
        }
        if (copied > 0 && s_line_cb) {
            s_line_cb(buf);
        }
        return 0;
    }
    return 0;
}

static const struct ble_gatt_svc_def s_gatt_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &s_nus_svc_uuid.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid = &s_nus_rx_uuid.u,
                .access_cb = nus_gatt_access_cb,
                .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            {
                .uuid = &s_nus_tx_uuid.u,
                .access_cb = nus_gatt_access_cb,
                .val_handle = &s_nus_tx_val_handle,
                .flags = BLE_GATT_CHR_F_NOTIFY,
            },
            { 0 }
        },
    },
    { 0 }
};

static int ble_disc_event_cb(struct ble_gap_event* event, void* arg) {
    (void)arg;
    if (event->type == BLE_GAP_EVENT_DISC && s_adv_cb) {
        struct ble_hs_adv_fields fields;
        char name[33] = {0};
        if (ble_hs_adv_parse_fields(&fields, event->disc.data, event->disc.length_data) == 0) {
            if (fields.name && fields.name_len > 0) {
                size_t n = fields.name_len < 32 ? fields.name_len : 32;
                memcpy(name, fields.name, n);
                name[n] = '\0';
            }
        }
        s_adv_cb(event->disc.addr.val, event->disc.rssi, name);
    } else if (event->type == BLE_GAP_EVENT_DISC_COMPLETE) {
        if (s_ble_scan_want && s_ble_synced) {
            ble_usb_bridge_start_passive_scan(s_adv_cb);
        }
    }
    return 0;
}

static void ble_start_advertising(void) {
    struct ble_hs_adv_fields fields;
    memset(&fields, 0, sizeof(fields));
    fields.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP;
    fields.name = (uint8_t*)BLE_DEVICE_NAME;
    fields.name_len = strlen(BLE_DEVICE_NAME);
    fields.name_is_complete = 1;
    ble_gap_adv_set_fields(&fields);

    struct ble_hs_adv_fields rsp;
    memset(&rsp, 0, sizeof(rsp));
    rsp.uuids128 = &s_nus_svc_uuid;
    rsp.num_uuids128 = 1;
    rsp.uuids128_is_complete = 1;
    ble_gap_adv_rsp_set_fields(&rsp);

    struct ble_gap_adv_params adv_params;
    memset(&adv_params, 0, sizeof(adv_params));
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    ble_gap_adv_start(s_own_addr_type, NULL, BLE_HS_FOREVER, &adv_params, ble_gap_event_cb, NULL);
}

static int ble_gap_event_cb(struct ble_gap_event* event, void* arg) {
    (void)arg;
    switch (event->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (event->connect.status == 0) {
            s_conn_handle = event->connect.conn_handle;
            s_nus_notify_enabled = true;
        } else {
            ble_start_advertising();
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        s_conn_handle = BLE_HS_CONN_HANDLE_NONE;
        s_nus_notify_enabled = false;
        ble_start_advertising();
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (event->subscribe.attr_handle == s_nus_tx_val_handle) {
            s_nus_notify_enabled = event->subscribe.cur_notify;
        }
        break;
    default:
        break;
    }
    return 0;
}

static void ble_on_sync(void) {
    ble_hs_util_ensure_addr(0);
    ble_hs_id_infer_auto(0, &s_own_addr_type);
    s_ble_synced = true;
    ble_start_advertising();
    if (s_ble_scan_want && s_adv_cb) {
        ble_usb_bridge_start_passive_scan(s_adv_cb);
    }
}

static void nimble_host_task(void* param) {
    (void)param;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

static void usb_rx_task(void* arg) {
    (void)arg;
    uint8_t rx[64];
    char line[240];
    size_t len = 0;

    while (1) {
        int n = usb_serial_jtag_read_bytes(rx, sizeof(rx), pdMS_TO_TICKS(50));
        if (n <= 0) continue;
        for (int i = 0; i < n; i++) {
            char c = (char)rx[i];
            if (c == '\r' || c == '\n') {
                if (len > 0) {
                    line[len] = '\0';
                    if (s_line_cb) s_line_cb(line);
                    len = 0;
                }
            } else if (c >= 0x20 && c < 0x7F) {
                if (len < sizeof(line) - 1) line[len++] = c;
            }
        }
    }
}

esp_err_t ble_usb_bridge_init(client_line_cb_t on_line) {
    s_line_cb = on_line;

    /* Native USB-C Serial/JTAG text interface */
    usb_serial_jtag_driver_config_t usb_cfg = {
        .tx_buffer_size = 1024,
        .rx_buffer_size = 1024,
    };
    esp_err_t err = usb_serial_jtag_driver_install(&usb_cfg);
    if (err == ESP_OK) {
        xTaskCreate(usb_rx_task, "usb_cli_rx", 4096, NULL, 4, NULL);
    } else {
        ESP_LOGW(TAG, "USB Serial/JTAG install returned %s", esp_err_to_name(err));
    }

    /* NimBLE GATT Nordic UART Service for Phone/PC Bluetooth texting */
    ESP_ERROR_CHECK(nimble_port_init());
    ble_hs_cfg.sync_cb = ble_on_sync;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_svc_gap_device_name_set(BLE_DEVICE_NAME);
    ESP_ERROR_CHECK(ble_gatts_count_cfg(s_gatt_svcs));
    ESP_ERROR_CHECK(ble_gatts_add_svcs(s_gatt_svcs));
    nimble_port_freertos_init(nimble_host_task);
    return ESP_OK;
}

void ble_usb_bridge_send_text(const char* text) {
    if (!text) return;
    char out[260];
    int n = snprintf(out, sizeof(out), "%s\r\n", text);
    if (n <= 0) return;

    /* Send to USB-C Serial/JTAG */
    usb_serial_jtag_write_bytes((const uint8_t*)out, (size_t)n, pdMS_TO_TICKS(20));

    /* Send to BLE NUS subscriber if connected */
    if (s_conn_handle != BLE_HS_CONN_HANDLE_NONE && s_nus_notify_enabled) {
        struct os_mbuf* om = ble_hs_mbuf_from_flat(out, (uint16_t)n);
        if (om) {
            ble_gatts_notify_custom(s_conn_handle, s_nus_tx_val_handle, om);
        }
    }
}

bool ble_usb_bridge_ble_connected(void) {
    return (s_conn_handle != BLE_HS_CONN_HANDLE_NONE);
}

esp_err_t ble_usb_bridge_start_passive_scan(ble_passive_adv_cb_t cb) {
    s_adv_cb = cb;
    s_ble_scan_want = true;
    if (!s_ble_synced) return ESP_OK;

    ble_gap_disc_cancel();
    struct ble_gap_disc_params params;
    memset(&params, 0, sizeof(params));
    params.passive = 1; /* Strictly passive observation: no SCAN_REQ packets transmitted */
    params.filter_duplicates = 1;
    params.itvl = 0x50;
    params.window = 0x30;
    int rc = ble_gap_disc(s_own_addr_type, 5000, &params, ble_disc_event_cb, NULL);
    return (rc == 0 || rc == BLE_HS_EALREADY) ? ESP_OK : ESP_FAIL;
}

void ble_usb_bridge_stop_passive_scan(void) {
    s_ble_scan_want = false;
    if (s_ble_synced) {
        ble_gap_disc_cancel();
    }
}
