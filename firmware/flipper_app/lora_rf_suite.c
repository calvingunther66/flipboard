#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_serial.h>
#include <furi_hal_serial_control.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/submenu.h>
#include <gui/modules/text_box.h>
#include <gui/modules/text_input.h>
#include <gui/modules/widget.h>
#include <gui/view.h>
#include <gui/elements.h>
#include <dialogs/dialogs.h>
#include <storage/storage.h>
#include <expansion/expansion.h>
#include <string.h>
#include <stdio.h>
#include "protocol.h"

#define UART_BAUD_RATE 115200
#define RX_STREAM_SIZE 2048
#define LOG_MAX_CHARS  3072
#define OTA_CHUNK_SIZE 256
#define OTA_DIR_PATH   APP_DATA_PATH("firmware")

typedef enum {
    ViewMainMenu = 0,
    ViewLoraModeMenu,
    ViewLogBox,
    ViewTextInput,
    ViewInfoWidget,
    ViewTrackerMenu,
    ViewTargets,
    ViewLocate,
} AppView;

typedef enum {
    MenuStatus = 0,
    MenuScanWifi,
    MenuScanBle,
    MenuScanDual,
    MenuScanStop,
    MenuTracker,
    MenuSendLoraA,
    MenuLoraModes,
    MenuLiveLog,
    MenuFlashA,
    MenuFlashB,
    MenuFlashInfo,
} MainMenuItem;

typedef enum {
    TrkFindAp = 0,
    TrkFindSta,
    TrkFindBle,
    TrkChanAct,
    TrkStop,
} TrackerMenuItem;

#define TRK_MAX_TARGETS 24

/* One discovered candidate shown in the pick-list. */
typedef struct {
    uint8_t kind;
    uint8_t chan;
    int8_t  rssi;
    uint8_t mac[6];
    char    name[TRACK_NAME_MAX + 1];
} TrkTarget;

/* Model for the live target pick-list (ViewTargets). */
typedef struct {
    TrkTarget items[TRK_MAX_TARGETS];
    uint8_t   count;
    uint8_t   sel;
    uint8_t   mode; /* rf_track_mode_t find in progress */
} TargetsModel;

/* Model for the live RSSI locator meter (ViewLocate). */
typedef struct {
    uint8_t kind;
    uint8_t chan;
    uint8_t mac[6];
    char    name[TRACK_NAME_MAX + 1];
    int8_t  rssi_a, rssi_b;   /* latest per board, -128 = no signal */
    int8_t  peak_a, peak_b;   /* peak-hold per board */
    uint8_t pps_a, pps_b;
    uint16_t age_a, age_b;
    bool    have_a, have_b;
    int16_t warm_ref;         /* rssi*4 EMA for warmer/colder, -1 = unset */
} LocateModel;

typedef enum {
    ModeA_MeshText = 0,
    ModeA_MeshProto,
    ModeA_MeshCore,
    ModeA_LoRaWAN,
} ModeMenuItem;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    Submenu* main_menu;
    Submenu* mode_menu;
    Submenu* tracker_menu;
    View* targets_view;
    View* locate_view;
    TextBox* text_box;
    TextInput* text_input;
    Widget* info_widget;
    DialogsApp* dialogs;
    Storage* storage;
    Expansion* expansion;

    FuriHalSerialHandle* serial;
    FuriStreamBuffer* rx_stream;
    FuriThread* rx_thread;
    FuriMutex* log_mutex;
    FuriString* log_str;
    volatile bool running;
    uint8_t tx_seq;

    /* Text input buffer */
    uint8_t lora_tx_target;
    char input_buf[160];

    /* OTA sync */
    FuriSemaphore* ota_ack_sem;
    volatile uint8_t ota_ack_status;
    volatile uint32_t ota_ack_offset;
    char ota_ack_msg[48];
} LoraSuiteApp;

static void app_log_append(LoraSuiteApp* app, const char* line) {
    if (!app || !line) return;
    furi_mutex_acquire(app->log_mutex, FuriWaitForever);
    if (furi_string_size(app->log_str) > LOG_MAX_CHARS) {
        /* Trim oldest half to keep memory bounded */
        furi_string_right(app->log_str, furi_string_size(app->log_str) / 2);
    }
    furi_string_cat_str(app->log_str, line);
    furi_string_cat_str(app->log_str, "\n");
    text_box_set_text(app->text_box, furi_string_get_cstr(app->log_str));
    text_box_set_focus(app->text_box, TextBoxFocusEnd);
    furi_mutex_release(app->log_mutex);
}

static bool app_uart_send(LoraSuiteApp* app, uint8_t dst, uint8_t cmd, const void* payload, uint16_t len) {
    if (!app || !app->serial) return false;
    proto_frame_t f;
    memset(&f, 0, sizeof(f));
    f.dst = dst;
    f.src = NODE_FLIPPER;
    f.cmd = cmd;
    f.seq = ++app->tx_seq;
    if (payload && len > 0) {
        if (len > PROTO_MAX_PAYLOAD) len = PROTO_MAX_PAYLOAD;
        memcpy(f.payload, payload, len);
        f.len = len;
    }
    uint8_t raw[PROTO_MAX_FRAME];
    size_t n = proto_encode(&f, raw, sizeof(raw));
    if (n == 0) return false;
    furi_hal_serial_tx(app->serial, raw, n);
    furi_hal_serial_tx_wait_complete(app->serial);
    return true;
}

static void uart_irq_rx_cb(FuriHalSerialHandle* handle, FuriHalSerialRxEvent event, void* ctx) {
    LoraSuiteApp* app = (LoraSuiteApp*)ctx;
    if (event == FuriHalSerialRxEventData) {
        uint8_t byte = furi_hal_serial_async_rx(handle);
        furi_stream_buffer_send(app->rx_stream, &byte, 1, 0);
    }
}

static int32_t rx_worker_thread(void* ctx) {
    LoraSuiteApp* app = (LoraSuiteApp*)ctx;
    proto_parser_t parser;
    proto_parser_init(&parser);
    proto_frame_t frame;
    uint8_t buf[64];

    while (app->running) {
        size_t n = furi_stream_buffer_receive(app->rx_stream, buf, sizeof(buf), 50);
        for (size_t i = 0; i < n; i++) {
            if (proto_parser_feed(&parser, buf[i], &frame)) {
                if (frame.cmd == CMD_OTA_ACK && frame.len >= 5) {
                    app->ota_ack_status = frame.payload[0];
                    app->ota_ack_offset = (uint32_t)frame.payload[1] |
                                          ((uint32_t)frame.payload[2] << 8) |
                                          ((uint32_t)frame.payload[3] << 16) |
                                          ((uint32_t)frame.payload[4] << 24);
                    size_t mlen = (frame.len > 5) ? (frame.len - 5) : 0;
                    if (mlen >= sizeof(app->ota_ack_msg)) mlen = sizeof(app->ota_ack_msg) - 1;
                    memcpy(app->ota_ack_msg, &frame.payload[5], mlen);
                    app->ota_ack_msg[mlen] = '\0';
                    furi_semaphore_release(app->ota_ack_sem);
                } else if (frame.cmd == CMD_TRACK_FOUND && frame.len >= 9) {
                    uint8_t kind = frame.payload[0];
                    uint8_t chan = frame.payload[1];
                    int8_t rssi = (int8_t)frame.payload[2];
                    const uint8_t* mac = &frame.payload[3];
                    size_t nlen = (frame.len > 9) ? (frame.len - 9) : 0;
                    if (nlen > TRACK_NAME_MAX) nlen = TRACK_NAME_MAX;
                    with_view_model(
                        app->targets_view, TargetsModel * m,
                        {
                            int idx = -1;
                            for (uint8_t i = 0; i < m->count; i++) {
                                if (memcmp(m->items[i].mac, mac, 6) == 0) { idx = i; break; }
                            }
                            if (idx < 0 && m->count < TRK_MAX_TARGETS) idx = m->count++;
                            if (idx >= 0) {
                                TrkTarget* t = &m->items[idx];
                                t->kind = kind;
                                t->chan = chan;
                                t->rssi = rssi;
                                memcpy(t->mac, mac, 6);
                                memcpy(t->name, &frame.payload[9], nlen);
                                t->name[nlen] = '\0';
                            }
                        },
                        true);
                } else if (frame.cmd == CMD_TRACK_UPDATE && frame.len >= 6) {
                    uint8_t board = frame.payload[0];
                    int8_t rssi = (int8_t)frame.payload[1];
                    int8_t peak = (int8_t)frame.payload[2];
                    uint8_t pps = frame.payload[3];
                    uint16_t age = (uint16_t)frame.payload[4] | ((uint16_t)frame.payload[5] << 8);
                    with_view_model(
                        app->locate_view, LocateModel * m,
                        {
                            if (board == NODE_ESP32_B) {
                                m->rssi_b = rssi; m->peak_b = peak; m->pps_b = pps;
                                m->age_b = age; m->have_b = true;
                            } else {
                                m->rssi_a = rssi; m->peak_a = peak; m->pps_a = pps;
                                m->age_a = age; m->have_a = true;
                            }
                            int8_t best = -128;
                            if (m->have_a && m->rssi_a > best) best = m->rssi_a;
                            if (m->have_b && m->rssi_b > best) best = m->rssi_b;
                            if (best > -128) {
                                if (m->warm_ref < 0) m->warm_ref = (int16_t)best * 4;
                                else m->warm_ref += ((int16_t)best * 4 - m->warm_ref) / 8;
                            }
                        },
                        true);
                } else if (frame.cmd == CMD_PONG || frame.cmd == CMD_LORA_RECV_TEXT ||
                           frame.cmd == CMD_SCAN_RESULT || frame.cmd == CMD_LOG_TEXT) {
                    char line[PROTO_MAX_PAYLOAD + 1];
                    memcpy(line, frame.payload, frame.len);
                    line[frame.len] = '\0';
                    app_log_append(app, line);
                }
            }
        }
    }
    return 0;
}

static bool ota_wait_ack(LoraSuiteApp* app, uint32_t timeout_ms) {
    return (furi_semaphore_acquire(app->ota_ack_sem, timeout_ms) == FuriStatusOk &&
            app->ota_ack_status == 0);
}

static void run_uart_ota(LoraSuiteApp* app, uint8_t target_node) {
    const char* name = (target_node == NODE_ESP32_A) ? "ESP32-S3 A" : "ESP32-S3 B";
    storage_simply_mkdir(app->storage, APP_DATA_PATH(""));
    storage_simply_mkdir(app->storage, OTA_DIR_PATH);

    FuriString* path = furi_string_alloc_set_str(OTA_DIR_PATH);
    DialogsFileBrowserOptions opts;
    dialog_file_browser_set_basic_options(&opts, ".bin", NULL);
    opts.base_path = OTA_DIR_PATH;
    opts.hide_ext = false;

    bool picked = dialog_file_browser_show(app->dialogs, path, path, &opts);
    if (!picked) {
        furi_string_free(path);
        return;
    }

    view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
    char msg[128];
    snprintf(msg, sizeof(msg), "[OTA] Target: %s", name);
    app_log_append(app, msg);
    app_log_append(app, furi_string_get_cstr(path));

    File* file = storage_file_alloc(app->storage);
    if (!storage_file_open(file, furi_string_get_cstr(path), FSAM_READ, FSOM_OPEN_EXISTING)) {
        app_log_append(app, "[OTA] Failed to open .bin file");
        storage_file_free(file);
        furi_string_free(path);
        return;
    }

    uint32_t total_size = (uint32_t)storage_file_size(file);
    if (total_size == 0) {
        app_log_append(app, "[OTA] Empty file");
        storage_file_close(file);
        storage_file_free(file);
        furi_string_free(path);
        return;
    }

    /* Pass 1: compute CRC32 */
    app_log_append(app, "[OTA] Computing CRC32...");
    uint32_t crc = 0;
    uint8_t chunk[OTA_CHUNK_SIZE];
    while (true) {
        uint16_t r = storage_file_read(file, chunk, sizeof(chunk));
        if (r == 0) break;
        crc = proto_crc32_update(crc, chunk, r);
    }
    storage_file_seek(file, 0, true);

    /* Drain stale ACK tokens */
    while (furi_semaphore_acquire(app->ota_ack_sem, 0) == FuriStatusOk) {}

    /* Send OTA_BEGIN */
    uint8_t begin_payload[8] = {
        (uint8_t)(total_size & 0xFF),
        (uint8_t)((total_size >> 8) & 0xFF),
        (uint8_t)((total_size >> 16) & 0xFF),
        (uint8_t)((total_size >> 24) & 0xFF),
        (uint8_t)(crc & 0xFF),
        (uint8_t)((crc >> 8) & 0xFF),
        (uint8_t)((crc >> 16) & 0xFF),
        (uint8_t)((crc >> 24) & 0xFF),
    };
    snprintf(msg, sizeof(msg), "[OTA] Begin %luB CRC=0x%08lX",
             (unsigned long)total_size, (unsigned long)crc);
    app_log_append(app, msg);

    app_uart_send(app, target_node, CMD_OTA_BEGIN, begin_payload, sizeof(begin_payload));
    if (!ota_wait_ack(app, 5000)) {
        snprintf(msg, sizeof(msg), "[OTA] Begin failed: %s", app->ota_ack_msg);
        app_log_append(app, msg);
        storage_file_close(file);
        storage_file_free(file);
        furi_string_free(path);
        return;
    }

    /* Stream OTA_CHUNK frames */
    uint32_t offset = 0;
    uint32_t last_pct = 0;
    bool ok = true;
    uint8_t pkt[4 + OTA_CHUNK_SIZE];

    while (offset < total_size) {
        uint16_t r = storage_file_read(file, &pkt[4], OTA_CHUNK_SIZE);
        if (r == 0) break;
        pkt[0] = (uint8_t)(offset & 0xFF);
        pkt[1] = (uint8_t)((offset >> 8) & 0xFF);
        pkt[2] = (uint8_t)((offset >> 16) & 0xFF);
        pkt[3] = (uint8_t)((offset >> 24) & 0xFF);

        bool chunk_ok = false;
        for (int attempt = 0; attempt < 3; attempt++) {
            app_uart_send(app, target_node, CMD_OTA_CHUNK, pkt, (uint16_t)(4 + r));
            if (ota_wait_ack(app, 3000)) {
                chunk_ok = true;
                break;
            }
        }
        if (!chunk_ok) {
            snprintf(msg, sizeof(msg), "[OTA] Chunk fail @%lu: %s",
                     (unsigned long)offset, app->ota_ack_msg);
            app_log_append(app, msg);
            ok = false;
            break;
        }
        offset += r;
        uint32_t pct = (offset * 100U) / total_size;
        if (pct >= last_pct + 10 || offset == total_size) {
            last_pct = pct;
            snprintf(msg, sizeof(msg), "[OTA] %lu%% (%lu/%lu)",
                     (unsigned long)pct, (unsigned long)offset, (unsigned long)total_size);
            app_log_append(app, msg);
        }
    }

    if (ok) {
        app_uart_send(app, target_node, CMD_OTA_END, NULL, 0);
        if (ota_wait_ack(app, 5000)) {
            app_log_append(app, "[OTA] SUCCESS! Node rebooting.");
        } else {
            snprintf(msg, sizeof(msg), "[OTA] End failed: %s", app->ota_ack_msg);
            app_log_append(app, msg);
        }
    }

    storage_file_close(file);
    storage_file_free(file);
    furi_string_free(path);
}

static void text_input_done_cb(void* ctx) {
    LoraSuiteApp* app = (LoraSuiteApp*)ctx;
    if (app->input_buf[0] != '\0') {
        app_uart_send(app, app->lora_tx_target, CMD_LORA_SEND_TEXT,
                      app->input_buf, (uint16_t)strlen(app->input_buf));
        char msg[200];
        snprintf(msg, sizeof(msg), "[TX LoRa] %s", app->input_buf);
        app_log_append(app, msg);
    }
    view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
}

static void mode_menu_cb(void* ctx, uint32_t index) {
    LoraSuiteApp* app = (LoraSuiteApp*)ctx;
    uint8_t dst = NODE_LORA_A;
    uint8_t mode = LORA_MODE_MESHTASTIC_TEXT;
    switch (index) {
    case ModeA_MeshText:  mode = LORA_MODE_MESHTASTIC_TEXT;  break;
    case ModeA_MeshProto: mode = LORA_MODE_MESHTASTIC_PROTO; break;
    case ModeA_MeshCore:  mode = LORA_MODE_MESHCORE;         break;
    case ModeA_LoRaWAN:   mode = LORA_MODE_LORAWAN_AT;       break;
    default: break;
    }
    uint8_t payload[5] = { mode, 0, 0, 0, 0 }; /* baud=0 selects protocol default */
    app_uart_send(app, dst, CMD_LORA_SET_MODE, payload, sizeof(payload));
    view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
}

static void main_menu_cb(void* ctx, uint32_t index) {
    LoraSuiteApp* app = (LoraSuiteApp*)ctx;
    switch (index) {
    case MenuStatus:
        app_log_append(app, "--- Pinging A & B ---");
        app_uart_send(app, NODE_ESP32_A, CMD_PING, NULL, 0);
        app_uart_send(app, NODE_ESP32_B, CMD_PING, NULL, 0);
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
        break;
    case MenuScanWifi: {
        uint8_t m = SCAN_MODE_WIFI;
        app_log_append(app, "[Survey] Passive Wi-Fi (A:ch1-6 B:ch7-13)");
        app_uart_send(app, NODE_ALL, CMD_SCAN_START, &m, 1);
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
        break;
    }
    case MenuScanBle: {
        uint8_t m = SCAN_MODE_BLE;
        app_log_append(app, "[Survey] Passive BLE (A+B)");
        app_uart_send(app, NODE_ALL, CMD_SCAN_START, &m, 1);
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
        break;
    }
    case MenuScanDual: {
        uint8_t m = SCAN_MODE_DUAL;
        app_log_append(app, "[Survey] Passive Wi-Fi + BLE (A+B)");
        app_uart_send(app, NODE_ALL, CMD_SCAN_START, &m, 1);
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
        break;
    }
    case MenuScanStop:
        app_uart_send(app, NODE_ALL, CMD_SCAN_STOP, NULL, 0);
        app_log_append(app, "[Survey] Stopped");
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
        break;
    case MenuTracker:
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewTrackerMenu);
        break;
    case MenuSendLoraA:
        app->lora_tx_target = NODE_LORA_A;
        app->input_buf[0] = '\0';
        text_input_set_header_text(app->text_input, "Send via LoRa:");
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewTextInput);
        break;
    case MenuLoraModes:
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLoraModeMenu);
        break;
    case MenuLiveLog:
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
        break;
    case MenuFlashA:
        run_uart_ota(app, NODE_ESP32_A);
        break;
    case MenuFlashB:
        run_uart_ota(app, NODE_ESP32_B);
        break;
    case MenuFlashInfo:
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewInfoWidget);
        break;
    default:
        break;
    }
}

/* ---- Tracker / Locator views ---- */

static int rssi_pct(int8_t rssi) {
    if (rssi <= -95) return 0;
    if (rssi >= -35) return 100;
    return (rssi + 95) * 100 / 60;
}

static void start_locate(LoraSuiteApp* app, const TrkTarget* t) {
    uint8_t p[8];
    p[0] = t->kind;
    p[1] = t->chan;
    memcpy(&p[2], t->mac, 6);
    app_uart_send(app, NODE_ALL, CMD_TRACK_SET_TARGET, p, sizeof(p));
    uint8_t m = TRACK_MODE_LOCATE;
    app_uart_send(app, NODE_ALL, CMD_TRACK_START, &m, 1);
    with_view_model(
        app->locate_view, LocateModel * lm,
        {
            memset(lm, 0, sizeof(*lm));
            lm->kind = t->kind;
            lm->chan = t->chan;
            memcpy(lm->mac, t->mac, 6);
            strncpy(lm->name, t->name, TRACK_NAME_MAX);
            lm->rssi_a = lm->rssi_b = lm->peak_a = lm->peak_b = -128;
            lm->warm_ref = -1;
        },
        true);
    view_dispatcher_switch_to_view(app->view_dispatcher, ViewLocate);
}

static void targets_draw_cb(Canvas* canvas, void* model) {
    TargetsModel* m = model;
    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    const char* ms = (m->mode == TRACK_MODE_FIND_BLE) ? "BLE"
                     : (m->mode == TRACK_MODE_FIND_STA) ? "Devices" : "APs";
    char hdr[32];
    snprintf(hdr, sizeof(hdr), "Find %s: %u  OK=track", ms, m->count);
    canvas_draw_str(canvas, 2, 9, hdr);
    canvas_draw_line(canvas, 0, 11, 127, 11);
    if (m->count == 0) {
        canvas_draw_str(canvas, 2, 32, "scanning (passive)...");
        return;
    }
    int rows = 5;
    int top = (m->sel >= rows) ? (m->sel - rows + 1) : 0;
    for (int i = 0; i < rows && (top + i) < m->count; i++) {
        int idx = top + i;
        int y = 21 + i * 9;
        TrkTarget* t = &m->items[idx];
        if (idx == m->sel) {
            canvas_draw_box(canvas, 0, y - 8, 128, 9);
            canvas_set_color(canvas, ColorWhite);
        }
        char macs[18];
        snprintf(macs, sizeof(macs), "%02X%02X%02X%02X%02X%02X",
                 t->mac[0], t->mac[1], t->mac[2], t->mac[3], t->mac[4], t->mac[5]);
        char row[40];
        snprintf(row, sizeof(row), "%4d %s", t->rssi, t->name[0] ? t->name : macs);
        canvas_draw_str(canvas, 2, y, row);
        if (idx == m->sel) canvas_set_color(canvas, ColorBlack);
    }
}

static bool targets_input_cb(InputEvent* event, void* ctx) {
    LoraSuiteApp* app = ctx;
    if (event->type != InputTypeShort && event->type != InputTypeRepeat) return false;
    if (event->key == InputKeyUp) {
        with_view_model(app->targets_view, TargetsModel * m, { if (m->sel > 0) m->sel--; }, true);
        return true;
    }
    if (event->key == InputKeyDown) {
        with_view_model(
            app->targets_view, TargetsModel * m, { if (m->sel + 1 < m->count) m->sel++; }, true);
        return true;
    }
    if (event->key == InputKeyOk) {
        TrkTarget sel;
        bool ok = false;
        with_view_model(
            app->targets_view, TargetsModel * m,
            { if (m->count) { sel = m->items[m->sel]; ok = true; } }, false);
        if (ok) start_locate(app, &sel);
        return true;
    }
    return false;
}

static void locate_draw_cb(Canvas* canvas, void* model) {
    LocateModel* m = model;
    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    const char* k = (m->kind == TRACK_KIND_BLE) ? "BLE"
                    : (m->kind == TRACK_KIND_WIFI_STA) ? "STA" : "AP";
    char hdr[34];
    if (m->name[0])
        snprintf(hdr, sizeof(hdr), "%s %s", k, m->name);
    else
        snprintf(hdr, sizeof(hdr), "%s %02X%02X%02X%02X%02X%02X", k,
                 m->mac[0], m->mac[1], m->mac[2], m->mac[3], m->mac[4], m->mac[5]);
    canvas_draw_str(canvas, 2, 9, hdr);

    int8_t best = -128, bestpeak = -128;
    if (m->have_a && m->rssi_a > best) best = m->rssi_a;
    if (m->have_b && m->rssi_b > best) best = m->rssi_b;
    if (m->peak_a > bestpeak) bestpeak = m->peak_a;
    if (m->peak_b > bestpeak) bestpeak = m->peak_b;

    int bx = 4, bw = 120, by = 14, bh = 12;
    canvas_draw_frame(canvas, bx, by, bw, bh);
    int fill = bw * rssi_pct(best) / 100;
    if (best > -128 && fill > 0) canvas_draw_box(canvas, bx, by, fill, bh);
    if (bestpeak > -128) {
        int ppx = bx + bw * rssi_pct(bestpeak) / 100;
        canvas_draw_line(canvas, ppx, by - 2, ppx, by + bh + 1);
    }

    canvas_set_font(canvas, FontBigNumbers);
    char num[12];
    snprintf(num, sizeof(num), (best <= -128) ? "--" : "%d", best);
    canvas_draw_str_aligned(canvas, 60, 42, AlignCenter, AlignCenter, num);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 92, 44, "dBm");

    const char* wc = "...";
    if (best > -128 && m->warm_ref >= 0) {
        int ref = m->warm_ref / 4;
        wc = (best > ref + 1) ? "WARMER" : (best < ref - 1) ? "colder" : "hold";
    } else if (best <= -128) {
        wc = "no sig";
    }
    canvas_draw_str(canvas, 2, 54, wc);

    char lean[14];
    if (m->have_a && m->have_b && m->rssi_a > -128 && m->rssi_b > -128) {
        int d = m->rssi_a - m->rssi_b;
        if (d >= 4) snprintf(lean, sizeof(lean), "<A lean");
        else if (d <= -4) snprintf(lean, sizeof(lean), "lean B>");
        else snprintf(lean, sizeof(lean), "A=B mid");
    } else {
        snprintf(lean, sizeof(lean), "A/B..");
    }
    canvas_draw_str(canvas, 70, 54, lean);

    int pps = (m->pps_a > m->pps_b) ? m->pps_a : m->pps_b;
    int age = (m->age_a < m->age_b) ? m->age_a : m->age_b;
    char foot[26];
    snprintf(foot, sizeof(foot), "pps%d %dms  OK=reset", pps, age);
    canvas_draw_str(canvas, 2, 63, foot);
}

static bool locate_input_cb(InputEvent* event, void* ctx) {
    LoraSuiteApp* app = ctx;
    if (event->type == InputTypeShort && event->key == InputKeyOk) {
        with_view_model(
            app->locate_view, LocateModel * m,
            { m->peak_a = m->rssi_a; m->peak_b = m->rssi_b; m->warm_ref = -1; }, true);
        return true;
    }
    return false;
}

static uint32_t nav_targets_back_cb(void* ctx) {
    LoraSuiteApp* app = ctx;
    app_uart_send(app, NODE_ALL, CMD_TRACK_STOP, NULL, 0);
    return ViewTrackerMenu;
}

static uint32_t nav_locate_back_cb(void* ctx) {
    LoraSuiteApp* app = ctx;
    app_uart_send(app, NODE_ALL, CMD_TRACK_STOP, NULL, 0);
    return ViewTrackerMenu;
}

static void tracker_menu_cb(void* ctx, uint32_t index) {
    LoraSuiteApp* app = ctx;
    uint8_t mode;
    switch (index) {
    case TrkFindAp:  mode = TRACK_MODE_FIND_AP;  break;
    case TrkFindSta: mode = TRACK_MODE_FIND_STA; break;
    case TrkFindBle: mode = TRACK_MODE_FIND_BLE; break;
    case TrkChanAct: mode = TRACK_MODE_CHAN_ACT; break;
    case TrkStop:
    default:
        app_uart_send(app, NODE_ALL, CMD_TRACK_STOP, NULL, 0);
        app_log_append(app, "[Tracker] Stopped");
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
        return;
    }
    with_view_model(
        app->targets_view, TargetsModel * m, { m->count = 0; m->sel = 0; m->mode = mode; }, true);
    app_uart_send(app, NODE_ALL, CMD_TRACK_START, &mode, 1);
    if (mode == TRACK_MODE_CHAN_ACT) {
        app_log_append(app, "[Tracker] Channel activity (passive)");
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
    } else {
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewTargets);
    }
}

static uint32_t nav_exit_cb(void* ctx) {
    (void)ctx;
    return VIEW_NONE;
}

static uint32_t nav_to_main_cb(void* ctx) {
    (void)ctx;
    return ViewMainMenu;
}

int32_t lora_rf_suite_app(void* p) {
    (void)p;
    LoraSuiteApp* app = malloc(sizeof(LoraSuiteApp));
    memset(app, 0, sizeof(LoraSuiteApp));

    app->gui = furi_record_open(RECORD_GUI);
    app->dialogs = furi_record_open(RECORD_DIALOGS);
    app->storage = furi_record_open(RECORD_STORAGE);
    app->expansion = furi_record_open(RECORD_EXPANSION);
    expansion_disable(app->expansion);

    app->log_mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->log_str = furi_string_alloc_set_str("LoRa & RF Suite v" FW_VERSION_STR "\nUART: 115200 8N1 (pins 13/14)\n");
    app->ota_ack_sem = furi_semaphore_alloc(1, 0);
    app->rx_stream = furi_stream_buffer_alloc(RX_STREAM_SIZE, 1);

    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);

    app->main_menu = submenu_alloc();
    submenu_set_header(app->main_menu, "LoRa & 2.4GHz Suite");
    submenu_add_item(app->main_menu, "Ping / Node Status",     MenuStatus,    main_menu_cb, app);
    submenu_add_item(app->main_menu, "Survey: Wi-Fi (Passive)",MenuScanWifi,  main_menu_cb, app);
    submenu_add_item(app->main_menu, "Survey: BLE (Passive)",  MenuScanBle,   main_menu_cb, app);
    submenu_add_item(app->main_menu, "Survey: Dual Wi-Fi+BLE", MenuScanDual,  main_menu_cb, app);
    submenu_add_item(app->main_menu, "Survey: Stop",           MenuScanStop,  main_menu_cb, app);
    submenu_add_item(app->main_menu, "Tracker / Locator",      MenuTracker,   main_menu_cb, app);
    submenu_add_item(app->main_menu, "Text via LoRa",          MenuSendLoraA, main_menu_cb, app);
    submenu_add_item(app->main_menu, "LoRa Firmware Mode",     MenuLoraModes, main_menu_cb, app);
    submenu_add_item(app->main_menu, "Live Inbox / Log",       MenuLiveLog,   main_menu_cb, app);
    submenu_add_item(app->main_menu, "Flash ESP32-S3 A (OTA)", MenuFlashA,    main_menu_cb, app);
    submenu_add_item(app->main_menu, "Flash ESP32-S3 B (OTA)", MenuFlashB,    main_menu_cb, app);
    submenu_add_item(app->main_menu, "Flashing & Wiring Info", MenuFlashInfo, main_menu_cb, app);
    view_set_previous_callback(submenu_get_view(app->main_menu), nav_exit_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewMainMenu, submenu_get_view(app->main_menu));

    app->mode_menu = submenu_alloc();
    submenu_set_header(app->mode_menu, "LoRa Firmware Mode");
    submenu_add_item(app->mode_menu, "Meshtastic Text",  ModeA_MeshText,  mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "Meshtastic Proto", ModeA_MeshProto, mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "MeshCore",         ModeA_MeshCore,  mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "LoRaWAN AT",       ModeA_LoRaWAN,   mode_menu_cb, app);
    view_set_previous_callback(submenu_get_view(app->mode_menu), nav_to_main_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewLoraModeMenu, submenu_get_view(app->mode_menu));

    app->tracker_menu = submenu_alloc();
    submenu_set_header(app->tracker_menu, "Tracker / Locator (passive)");
    submenu_add_item(app->tracker_menu, "Find Wi-Fi AP",      TrkFindAp,  tracker_menu_cb, app);
    submenu_add_item(app->tracker_menu, "Find Device (STA)",  TrkFindSta, tracker_menu_cb, app);
    submenu_add_item(app->tracker_menu, "Find BLE Device",    TrkFindBle, tracker_menu_cb, app);
    submenu_add_item(app->tracker_menu, "Channel Activity",   TrkChanAct, tracker_menu_cb, app);
    submenu_add_item(app->tracker_menu, "Stop Tracker",       TrkStop,    tracker_menu_cb, app);
    view_set_previous_callback(submenu_get_view(app->tracker_menu), nav_to_main_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewTrackerMenu, submenu_get_view(app->tracker_menu));

    app->targets_view = view_alloc();
    view_allocate_model(app->targets_view, ViewModelTypeLocking, sizeof(TargetsModel));
    view_set_context(app->targets_view, app);
    view_set_draw_callback(app->targets_view, targets_draw_cb);
    view_set_input_callback(app->targets_view, targets_input_cb);
    view_set_previous_callback(app->targets_view, nav_targets_back_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewTargets, app->targets_view);

    app->locate_view = view_alloc();
    view_allocate_model(app->locate_view, ViewModelTypeLocking, sizeof(LocateModel));
    view_set_context(app->locate_view, app);
    view_set_draw_callback(app->locate_view, locate_draw_cb);
    view_set_input_callback(app->locate_view, locate_input_cb);
    view_set_previous_callback(app->locate_view, nav_locate_back_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewLocate, app->locate_view);

    app->text_box = text_box_alloc();
    text_box_set_font(app->text_box, TextBoxFontText);
    text_box_set_text(app->text_box, furi_string_get_cstr(app->log_str));
    view_set_previous_callback(text_box_get_view(app->text_box), nav_to_main_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewLogBox, text_box_get_view(app->text_box));

    app->text_input = text_input_alloc();
    text_input_set_result_callback(
        app->text_input, text_input_done_cb, app, app->input_buf, sizeof(app->input_buf), true);
    view_set_previous_callback(text_input_get_view(app->text_input), nav_to_main_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewTextInput, text_input_get_view(app->text_input));

    app->info_widget = widget_alloc();
    widget_add_text_scroll_element(
        app->info_widget, 0, 0, 128, 64,
        "UART OTA Flashing:\n"
        "- Works for ESP32-S3 A & B once booted with this dual-OTA firmware.\n"
        "- Put .bin files in SD:/apps_data/lora_rf_suite/firmware/\n"
        "- First-time flash of blank ESP32s & flashing stock LoRa32 V3 boards require USB-C (EN, GPIO0/BOOT, and UART0 are not wired to Flipper).\n"
        "- Phone/PC texting: pair BLE 'FlipperLoRa-A' (NUS) or plug USB-C.");
    view_set_previous_callback(widget_get_view(app->info_widget), nav_to_main_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewInfoWidget, widget_get_view(app->info_widget));

    /* Acquire Flipper USART (TX=pin13, RX=pin14) */
    app->serial = furi_hal_serial_control_acquire(FuriHalSerialIdUsart);
    if (app->serial) {
        furi_hal_serial_init(app->serial, UART_BAUD_RATE);
        furi_hal_serial_async_rx_start(app->serial, uart_irq_rx_cb, app, false);
    } else {
        app_log_append(app, "[WARN] USART busy!");
    }

    app->running = true;
    app->rx_thread = furi_thread_alloc_ex("LoraSuiteRx", 2048, rx_worker_thread, app);
    furi_thread_start(app->rx_thread);

    view_dispatcher_switch_to_view(app->view_dispatcher, ViewMainMenu);
    view_dispatcher_run(app->view_dispatcher);

    /* Cleanup */
    app->running = false;
    furi_thread_join(app->rx_thread);
    furi_thread_free(app->rx_thread);

    if (app->serial) {
        furi_hal_serial_async_rx_stop(app->serial);
        furi_hal_serial_deinit(app->serial);
        furi_hal_serial_control_release(app->serial);
    }

    view_dispatcher_remove_view(app->view_dispatcher, ViewMainMenu);
    view_dispatcher_remove_view(app->view_dispatcher, ViewLoraModeMenu);
    view_dispatcher_remove_view(app->view_dispatcher, ViewLogBox);
    view_dispatcher_remove_view(app->view_dispatcher, ViewTextInput);
    view_dispatcher_remove_view(app->view_dispatcher, ViewInfoWidget);
    view_dispatcher_remove_view(app->view_dispatcher, ViewTrackerMenu);
    view_dispatcher_remove_view(app->view_dispatcher, ViewTargets);
    view_dispatcher_remove_view(app->view_dispatcher, ViewLocate);
    view_dispatcher_free(app->view_dispatcher);

    submenu_free(app->main_menu);
    submenu_free(app->mode_menu);
    submenu_free(app->tracker_menu);
    view_free(app->targets_view);
    view_free(app->locate_view);
    text_box_free(app->text_box);
    text_input_free(app->text_input);
    widget_free(app->info_widget);

    furi_stream_buffer_free(app->rx_stream);
    furi_semaphore_free(app->ota_ack_sem);
    furi_string_free(app->log_str);
    furi_mutex_free(app->log_mutex);

    expansion_enable(app->expansion);
    furi_record_close(RECORD_EXPANSION);
    furi_record_close(RECORD_STORAGE);
    furi_record_close(RECORD_DIALOGS);
    furi_record_close(RECORD_GUI);
    free(app);
    return 0;
}
