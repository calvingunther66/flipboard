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
} AppView;

typedef enum {
    MenuStatus = 0,
    MenuScanWifi,
    MenuScanBle,
    MenuScanDual,
    MenuScanStop,
    MenuSendLoraA,
    MenuSendLoraB,
    MenuLoraModes,
    MenuLiveLog,
    MenuFlashA,
    MenuFlashB,
    MenuFlashInfo,
} MainMenuItem;

typedef enum {
    ModeA_MeshText = 0,
    ModeA_MeshProto,
    ModeA_MeshCore,
    ModeA_LoRaWAN,
    ModeB_MeshText,
    ModeB_MeshProto,
    ModeB_MeshCore,
    ModeB_LoRaWAN,
} ModeMenuItem;

typedef struct {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    Submenu* main_menu;
    Submenu* mode_menu;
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
        snprintf(msg, sizeof(msg), "[TX LoRa-%c] %s",
                 (app->lora_tx_target == NODE_LORA_A) ? 'A' : 'B', app->input_buf);
        app_log_append(app, msg);
    }
    view_dispatcher_switch_to_view(app->view_dispatcher, ViewLogBox);
}

static void mode_menu_cb(void* ctx, uint32_t index) {
    LoraSuiteApp* app = (LoraSuiteApp*)ctx;
    uint8_t dst = (index < ModeB_MeshText) ? NODE_LORA_A : NODE_LORA_B;
    uint8_t mode = LORA_MODE_MESHTASTIC_TEXT;
    switch (index) {
    case ModeA_MeshText:  case ModeB_MeshText:  mode = LORA_MODE_MESHTASTIC_TEXT;  break;
    case ModeA_MeshProto: case ModeB_MeshProto: mode = LORA_MODE_MESHTASTIC_PROTO; break;
    case ModeA_MeshCore:  case ModeB_MeshCore:  mode = LORA_MODE_MESHCORE;         break;
    case ModeA_LoRaWAN:   case ModeB_LoRaWAN:   mode = LORA_MODE_LORAWAN_AT;       break;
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
    case MenuSendLoraA:
        app->lora_tx_target = NODE_LORA_A;
        app->input_buf[0] = '\0';
        text_input_set_header_text(app->text_input, "Send via LoRa A:");
        view_dispatcher_switch_to_view(app->view_dispatcher, ViewTextInput);
        break;
    case MenuSendLoraB:
        app->lora_tx_target = NODE_LORA_B;
        app->input_buf[0] = '\0';
        text_input_set_header_text(app->text_input, "Send via LoRa B:");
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
    submenu_add_item(app->main_menu, "Text via LoRa A",        MenuSendLoraA, main_menu_cb, app);
    submenu_add_item(app->main_menu, "Text via LoRa B",        MenuSendLoraB, main_menu_cb, app);
    submenu_add_item(app->main_menu, "LoRa Firmware Mode",     MenuLoraModes, main_menu_cb, app);
    submenu_add_item(app->main_menu, "Live Inbox / Log",       MenuLiveLog,   main_menu_cb, app);
    submenu_add_item(app->main_menu, "Flash ESP32-S3 A (OTA)", MenuFlashA,    main_menu_cb, app);
    submenu_add_item(app->main_menu, "Flash ESP32-S3 B (OTA)", MenuFlashB,    main_menu_cb, app);
    submenu_add_item(app->main_menu, "Flashing & Wiring Info", MenuFlashInfo, main_menu_cb, app);
    view_set_previous_callback(submenu_get_view(app->main_menu), nav_exit_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewMainMenu, submenu_get_view(app->main_menu));

    app->mode_menu = submenu_alloc();
    submenu_set_header(app->mode_menu, "LoRa Firmware Mode");
    submenu_add_item(app->mode_menu, "LoRa A: Meshtastic Text",  ModeA_MeshText,  mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "LoRa A: Meshtastic Proto", ModeA_MeshProto, mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "LoRa A: MeshCore",         ModeA_MeshCore,  mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "LoRa A: LoRaWAN AT",       ModeA_LoRaWAN,   mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "LoRa B: Meshtastic Text",  ModeB_MeshText,  mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "LoRa B: Meshtastic Proto", ModeB_MeshProto, mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "LoRa B: MeshCore",         ModeB_MeshCore,  mode_menu_cb, app);
    submenu_add_item(app->mode_menu, "LoRa B: LoRaWAN AT",       ModeB_LoRaWAN,   mode_menu_cb, app);
    view_set_previous_callback(submenu_get_view(app->mode_menu), nav_to_main_cb);
    view_dispatcher_add_view(app->view_dispatcher, ViewLoraModeMenu, submenu_get_view(app->mode_menu));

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
    view_dispatcher_free(app->view_dispatcher);

    submenu_free(app->main_menu);
    submenu_free(app->mode_menu);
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
