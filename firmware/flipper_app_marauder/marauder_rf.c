#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_serial.h>
#include <furi_hal_serial_control.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <gui/modules/submenu.h>
#include <gui/modules/text_box.h>
#include <gui/modules/widget.h>
#include <expansion/expansion.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "protocol.h"

#define UART_BAUD_RATE 115200
#define RX_STREAM_SIZE 2048
#define LOG_MAX_CHARS 3072
#define MAX_APS 32

typedef enum { ViewMain = 0, ViewApList, ViewAttack, ViewLog, ViewInfo } AppView;
typedef enum { MainScan = 0, MainTargets, MainAttack, MainStop, MainLog, MainInfo } MainItem;
typedef enum {
    AtkDeauth = 0,
    AtkBeaconRandom,
    AtkBeaconRick,
    AtkBeaconFunny,
    AtkProbe,
    AtkPmkid,
} AtkItem;

typedef struct {
    uint8_t ch;
    uint8_t bssid[6];
    char ssid[33];
    bool sel;
} ApRec;

typedef struct {
    Gui* gui;
    ViewDispatcher* vd;
    Submenu* main_menu;
    Submenu* ap_menu;
    Submenu* atk_menu;
    TextBox* text_box;
    Widget* info;
    Expansion* expansion;

    FuriHalSerialHandle* serial;
    FuriStreamBuffer* rx_stream;
    FuriThread* rx_thread;
    FuriMutex* log_mutex;
    FuriString* log_str;
    volatile bool running;
    uint8_t tx_seq;

    FuriMutex* ap_mutex;
    ApRec aps[MAX_APS];
    uint16_t ap_count;
} App;

static void app_log_append(App* app, const char* line) {
    if(!app || !line) return;
    furi_mutex_acquire(app->log_mutex, FuriWaitForever);
    if(furi_string_size(app->log_str) > LOG_MAX_CHARS) {
        furi_string_right(app->log_str, furi_string_size(app->log_str) / 2);
    }
    furi_string_cat_str(app->log_str, line);
    furi_string_cat_str(app->log_str, "\n");
    text_box_set_text(app->text_box, furi_string_get_cstr(app->log_str));
    text_box_set_focus(app->text_box, TextBoxFocusEnd);
    furi_mutex_release(app->log_mutex);
}

static bool app_uart_send(App* app, uint8_t dst, uint8_t cmd, const void* payload, uint16_t len) {
    if(!app || !app->serial) return false;
    proto_frame_t f;
    memset(&f, 0, sizeof(f));
    f.dst = dst;
    f.src = NODE_FLIPPER;
    f.cmd = cmd;
    f.seq = ++app->tx_seq;
    if(payload && len > 0) {
        if(len > PROTO_MAX_PAYLOAD) len = PROTO_MAX_PAYLOAD;
        memcpy(f.payload, payload, len);
        f.len = len;
    }
    uint8_t raw[PROTO_MAX_FRAME];
    size_t n = proto_encode(&f, raw, sizeof(raw));
    if(n == 0) return false;
    furi_hal_serial_tx(app->serial, raw, n);
    furi_hal_serial_tx_wait_complete(app->serial);
    return true;
}

/* Parse one hex byte from two chars; returns -1 on failure. */
static int hex2(const char* s) {
    int hi = -1, lo = -1;
    char c = s[0];
    if(c >= '0' && c <= '9') hi = c - '0';
    else if(c >= 'a' && c <= 'f') hi = c - 'a' + 10;
    else if(c >= 'A' && c <= 'F') hi = c - 'A' + 10;
    c = s[1];
    if(c >= '0' && c <= '9') lo = c - '0';
    else if(c >= 'a' && c <= 'f') lo = c - 'a' + 10;
    else if(c >= 'A' && c <= 'F') lo = c - 'A' + 10;
    if(hi < 0 || lo < 0) return -1;
    return (hi << 4) | lo;
}

/* Find "AA:BB:CC:DD:EE:FF" anywhere in s; fill bssid; return true on success. */
static bool parse_mac(const char* s, uint8_t bssid[6]) {
    for(const char* p = s; p[0]; p++) {
        if(p[2] != ':') continue;
        bool ok = true;
        uint8_t tmp[6];
        const char* q = p;
        for(int i = 0; i < 6; i++) {
            int b = hex2(q);
            if(b < 0) {
                ok = false;
                break;
            }
            tmp[i] = (uint8_t)b;
            if(i < 5) {
                if(q[2] != ':') {
                    ok = false;
                    break;
                }
                q += 3;
            }
        }
        if(ok) {
            memcpy(bssid, tmp, 6);
            return true;
        }
    }
    return false;
}

/* Parse a "[x][WiFi] chN ...dBm AUTH AA:BB:.. \"ssid\"" survey line into the AP list. */
static void app_try_add_ap(App* app, const char* line) {
    if(!strstr(line, "[WiFi]")) return;
    uint8_t bssid[6];
    if(!parse_mac(line, bssid)) return;

    int ch = 0;
    const char* c = strstr(line, " ch");
    if(c) ch = atoi(c + 3);
    if(ch < 1 || ch > 14) ch = 1;

    char ssid[33] = {0};
    const char* q1 = strchr(line, '"');
    if(q1) {
        const char* q2 = strchr(q1 + 1, '"');
        if(q2 && q2 > q1 + 1) {
            size_t n = (size_t)(q2 - q1 - 1);
            if(n > sizeof(ssid) - 1) n = sizeof(ssid) - 1;
            memcpy(ssid, q1 + 1, n);
        }
    }

    furi_mutex_acquire(app->ap_mutex, FuriWaitForever);
    for(uint16_t i = 0; i < app->ap_count; i++) {
        if(memcmp(app->aps[i].bssid, bssid, 6) == 0) {
            furi_mutex_release(app->ap_mutex);
            return; /* dedupe */
        }
    }
    if(app->ap_count < MAX_APS) {
        ApRec* r = &app->aps[app->ap_count++];
        r->ch = (uint8_t)ch;
        memcpy(r->bssid, bssid, 6);
        strncpy(r->ssid, ssid[0] ? ssid : "<hidden>", sizeof(r->ssid) - 1);
        r->ssid[sizeof(r->ssid) - 1] = '\0';
        r->sel = false;
    }
    furi_mutex_release(app->ap_mutex);
}

static int32_t rx_worker_thread(void* ctx) {
    App* app = (App*)ctx;
    proto_parser_t parser;
    proto_parser_init(&parser);
    proto_frame_t frame;
    uint8_t buf[64];

    while(app->running) {
        size_t n = furi_stream_buffer_receive(app->rx_stream, buf, sizeof(buf), 50);
        for(size_t i = 0; i < n; i++) {
            if(proto_parser_feed(&parser, buf[i], &frame)) {
                if(frame.cmd == CMD_PONG || frame.cmd == CMD_SCAN_RESULT ||
                   frame.cmd == CMD_LOG_TEXT || frame.cmd == CMD_ATK_EVENT ||
                   frame.cmd == CMD_LORA_RECV_TEXT) {
                    char line[PROTO_MAX_PAYLOAD + 1];
                    memcpy(line, frame.payload, frame.len);
                    line[frame.len] = '\0';
                    if(frame.cmd == CMD_SCAN_RESULT) app_try_add_ap(app, line);
                    app_log_append(app, line);
                }
            }
        }
    }
    return 0;
}

/* ---- callbacks ---- */
static void ap_menu_cb(void* ctx, uint32_t index);

static void rebuild_ap_menu_cb(App* app) {
    /* re-add with the real callback (submenu_add_item needs the cb at add time) */
    submenu_reset(app->ap_menu);
    submenu_set_header(app->ap_menu, "Targets (OK toggles)");
    furi_mutex_acquire(app->ap_mutex, FuriWaitForever);
    if(app->ap_count == 0) {
        submenu_add_item(app->ap_menu, "<run Scan APs first>", 0xFFFF, ap_menu_cb, app);
    }
    for(uint16_t i = 0; i < app->ap_count; i++) {
        char label[48];
        snprintf(
            label,
            sizeof(label),
            "[%c] ch%u %s",
            app->aps[i].sel ? 'x' : ' ',
            (unsigned)app->aps[i].ch,
            app->aps[i].ssid);
        submenu_add_item(app->ap_menu, label, i, ap_menu_cb, app);
    }
    furi_mutex_release(app->ap_mutex);
}

static void ap_menu_cb(void* ctx, uint32_t index) {
    App* app = (App*)ctx;
    if(index < app->ap_count) {
        app->aps[index].sel = !app->aps[index].sel;
        rebuild_ap_menu_cb(app);
        submenu_set_selected_item(app->ap_menu, index);
    }
}

static uint16_t push_targets(App* app) {
    app_uart_send(app, NODE_ALL, CMD_ATK_CLEAR_TGTS, NULL, 0);
    uint16_t sent = 0;
    furi_mutex_acquire(app->ap_mutex, FuriWaitForever);
    for(uint16_t i = 0; i < app->ap_count; i++) {
        if(!app->aps[i].sel) continue;
        uint8_t p[7];
        p[0] = app->aps[i].ch;
        memcpy(&p[1], app->aps[i].bssid, 6);
        app_uart_send(app, NODE_ALL, CMD_ATK_ADD_TARGET, p, sizeof(p));
        sent++;
    }
    furi_mutex_release(app->ap_mutex);
    return sent;
}

static void atk_menu_cb(void* ctx, uint32_t index) {
    App* app = (App*)ctx;
    uint8_t type = ATK_DEAUTH;
    switch(index) {
    case AtkDeauth: type = ATK_DEAUTH; break;
    case AtkBeaconRandom: type = ATK_BEACON_RANDOM; break;
    case AtkBeaconRick: type = ATK_BEACON_RICKROLL; break;
    case AtkBeaconFunny: type = ATK_BEACON_FUNNY; break;
    case AtkProbe: type = ATK_PROBE_FLOOD; break;
    case AtkPmkid: type = ATK_PMKID_HARVEST; break;
    default: break;
    }

    if(type == ATK_DEAUTH) {
        uint16_t t = push_targets(app);
        char m[48];
        snprintf(m, sizeof(m), "[Flipper] %u target(s) sent", (unsigned)t);
        app_log_append(app, m);
    }
    uint8_t pl[2] = {type, 0};
    app_uart_send(app, NODE_ALL, CMD_ATK_START, pl, sizeof(pl));
    app_log_append(app, "[Flipper] attack start sent (authorized use only)");
    view_dispatcher_switch_to_view(app->vd, ViewLog);
}

static void main_menu_cb(void* ctx, uint32_t index) {
    App* app = (App*)ctx;
    switch(index) {
    case MainScan: {
        furi_mutex_acquire(app->ap_mutex, FuriWaitForever);
        app->ap_count = 0;
        furi_mutex_release(app->ap_mutex);
        uint8_t m = SCAN_MODE_WIFI;
        app_uart_send(app, NODE_ALL, CMD_SCAN_START, &m, 1);
        app_log_append(app, "[Scan] Passive Wi-Fi survey started; open Targets to pick");
        view_dispatcher_switch_to_view(app->vd, ViewLog);
        break;
    }
    case MainTargets:
        app_uart_send(app, NODE_ALL, CMD_SCAN_STOP, NULL, 0);
        rebuild_ap_menu_cb(app);
        view_dispatcher_switch_to_view(app->vd, ViewApList);
        break;
    case MainAttack:
        view_dispatcher_switch_to_view(app->vd, ViewAttack);
        break;
    case MainStop:
        app_uart_send(app, NODE_ALL, CMD_ATK_STOP, NULL, 0);
        app_uart_send(app, NODE_ALL, CMD_SCAN_STOP, NULL, 0);
        app_log_append(app, "[Stop] attack + scan stopped");
        view_dispatcher_switch_to_view(app->vd, ViewLog);
        break;
    case MainLog:
        view_dispatcher_switch_to_view(app->vd, ViewLog);
        break;
    case MainInfo:
        view_dispatcher_switch_to_view(app->vd, ViewInfo);
        break;
    default:
        break;
    }
}

static uint32_t nav_exit_cb(void* ctx) {
    UNUSED(ctx);
    return VIEW_NONE;
}
static uint32_t nav_to_main_cb(void* ctx) {
    UNUSED(ctx);
    return ViewMain;
}

static void uart_irq_rx_cb(FuriHalSerialHandle* handle, FuriHalSerialRxEvent event, void* ctx) {
    App* app = (App*)ctx;
    if(event == FuriHalSerialRxEventData) {
        uint8_t byte = furi_hal_serial_async_rx(handle);
        furi_stream_buffer_send(app->rx_stream, &byte, 1, 0);
    }
}

int32_t marauder_rf_app(void* p) {
    UNUSED(p);
    App* app = malloc(sizeof(App));
    memset(app, 0, sizeof(App));

    app->gui = furi_record_open(RECORD_GUI);
    app->expansion = furi_record_open(RECORD_EXPANSION);
    expansion_disable(app->expansion);

    app->log_mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->ap_mutex = furi_mutex_alloc(FuriMutexTypeNormal);
    app->log_str = furi_string_alloc_set_str(
        "Marauder RF (ESP32) v" FW_VERSION_STR "\nUART 115200 pins 13/14\nAuthorized/own-network use only\n");
    app->rx_stream = furi_stream_buffer_alloc(RX_STREAM_SIZE, 1);

    app->vd = view_dispatcher_alloc();
    view_dispatcher_attach_to_gui(app->vd, app->gui, ViewDispatcherTypeFullscreen);

    app->main_menu = submenu_alloc();
    submenu_set_header(app->main_menu, "Marauder RF");
    submenu_add_item(app->main_menu, "Scan APs (passive)", MainScan, main_menu_cb, app);
    submenu_add_item(app->main_menu, "Targets", MainTargets, main_menu_cb, app);
    submenu_add_item(app->main_menu, "Attacks", MainAttack, main_menu_cb, app);
    submenu_add_item(app->main_menu, "Stop", MainStop, main_menu_cb, app);
    submenu_add_item(app->main_menu, "Live Log", MainLog, main_menu_cb, app);
    submenu_add_item(app->main_menu, "Info / Safety", MainInfo, main_menu_cb, app);
    view_set_previous_callback(submenu_get_view(app->main_menu), nav_exit_cb);
    view_dispatcher_add_view(app->vd, ViewMain, submenu_get_view(app->main_menu));

    app->ap_menu = submenu_alloc();
    submenu_set_header(app->ap_menu, "Targets (OK toggles)");
    view_set_previous_callback(submenu_get_view(app->ap_menu), nav_to_main_cb);
    view_dispatcher_add_view(app->vd, ViewApList, submenu_get_view(app->ap_menu));

    app->atk_menu = submenu_alloc();
    submenu_set_header(app->atk_menu, "Attacks (authorized only)");
    submenu_add_item(app->atk_menu, "Deauth selected APs", AtkDeauth, atk_menu_cb, app);
    submenu_add_item(app->atk_menu, "Beacon spam: random", AtkBeaconRandom, atk_menu_cb, app);
    submenu_add_item(app->atk_menu, "Beacon spam: rickroll", AtkBeaconRick, atk_menu_cb, app);
    submenu_add_item(app->atk_menu, "Beacon spam: funny", AtkBeaconFunny, atk_menu_cb, app);
    submenu_add_item(app->atk_menu, "Probe-req flood", AtkProbe, atk_menu_cb, app);
    submenu_add_item(app->atk_menu, "PMKID/EAPOL harvest", AtkPmkid, atk_menu_cb, app);
    view_set_previous_callback(submenu_get_view(app->atk_menu), nav_to_main_cb);
    view_dispatcher_add_view(app->vd, ViewAttack, submenu_get_view(app->atk_menu));

    app->text_box = text_box_alloc();
    text_box_set_font(app->text_box, TextBoxFontText);
    text_box_set_text(app->text_box, furi_string_get_cstr(app->log_str));
    view_set_previous_callback(text_box_get_view(app->text_box), nav_to_main_cb);
    view_dispatcher_add_view(app->vd, ViewLog, text_box_get_view(app->text_box));

    app->info = widget_alloc();
    widget_add_text_scroll_element(
        app->info,
        0,
        0,
        128,
        64,
        "Marauder RF (ESP32-S3 node)\n"
        "Drives the dual-ESP firmware's active 2.4GHz suite over pins 13/14.\n"
        "- Scan APs, open Targets, press OK to select, then Attacks > Deauth.\n"
        "- Beacon/Probe/PMKID need no targets.\n"
        "LEGAL: transmit only against networks you own or are authorized to test. "
        "Deauth/beacon flooding against others may be illegal.");
    view_set_previous_callback(widget_get_view(app->info), nav_to_main_cb);
    view_dispatcher_add_view(app->vd, ViewInfo, widget_get_view(app->info));

    app->serial = furi_hal_serial_control_acquire(FuriHalSerialIdUsart);
    if(app->serial) {
        furi_hal_serial_init(app->serial, UART_BAUD_RATE);
        furi_hal_serial_async_rx_start(app->serial, uart_irq_rx_cb, app, false);
    } else {
        app_log_append(app, "[WARN] USART busy!");
    }

    app->running = true;
    app->rx_thread = furi_thread_alloc_ex("MarauderRfRx", 2048, rx_worker_thread, app);
    furi_thread_start(app->rx_thread);

    view_dispatcher_switch_to_view(app->vd, ViewMain);
    view_dispatcher_run(app->vd);

    app->running = false;
    furi_thread_join(app->rx_thread);
    furi_thread_free(app->rx_thread);

    if(app->serial) {
        furi_hal_serial_async_rx_stop(app->serial);
        furi_hal_serial_deinit(app->serial);
        furi_hal_serial_control_release(app->serial);
    }

    view_dispatcher_remove_view(app->vd, ViewMain);
    view_dispatcher_remove_view(app->vd, ViewApList);
    view_dispatcher_remove_view(app->vd, ViewAttack);
    view_dispatcher_remove_view(app->vd, ViewLog);
    view_dispatcher_remove_view(app->vd, ViewInfo);
    view_dispatcher_free(app->vd);

    submenu_free(app->main_menu);
    submenu_free(app->ap_menu);
    submenu_free(app->atk_menu);
    text_box_free(app->text_box);
    widget_free(app->info);

    furi_stream_buffer_free(app->rx_stream);
    furi_string_free(app->log_str);
    furi_mutex_free(app->log_mutex);
    furi_mutex_free(app->ap_mutex);

    expansion_enable(app->expansion);
    furi_record_close(RECORD_EXPANSION);
    furi_record_close(RECORD_GUI);
    free(app);
    return 0;
}
