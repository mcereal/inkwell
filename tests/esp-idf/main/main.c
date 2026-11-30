/*
 * Every platform call base/ makes, through the base/ API that makes it: the clock, the random
 * source, the wall clock behind a log line's timestamp, and the parts of base/ that are plain C
 * but have only ever been compiled for a hosted system. Then the loop: timers firing and counting
 * as a timerfd does, a disarmed one staying quiet, another task stopping the loop through its
 * wake, and the parts ESP-IDF does not have refusing. Then every other area: each one ESP-IDF has
 * no backend for refuses at run time rather than failing to link, and the ones that stand on
 * lwIP's sockets link - their entry points are referenced here, though not called, since a
 * socket wants the network stack started and this program starts none.
 */
#include "inkwell/base/env.h"
#include "inkwell/base/fd.h"
#include "inkwell/base/log.h"
#include "inkwell/base/random.h"
#include "inkwell/base/text.h"
#include "inkwell/base/time.h"
#include "inkwell/base/version.h"
#include "inkwell/base/wipe.h"
#include "inkwell/ble/central.h"
#include "inkwell/codec/signature.h"
#include "inkwell/io/dm.h"
#include "inkwell/io/netif.h"
#include "inkwell/io/pcm.h"
#include "inkwell/io/serial.h"
#include "inkwell/io/usb_storage.h"
#include "inkwell/net/fetch.h"
#include "inkwell/net/local.h"
#include "inkwell/net/mqtt.h"
#include "inkwell/net/resolve.h"
#include "inkwell/net/stream.h"
#include "inkwell/net/tcp.h"
#include "inkwell/net/tls.h"
#include "inkwell/runtime/crash.h"
#include "inkwell/runtime/loop.h"
#include "inkwell/runtime/signals.h"
#include "inkwell/runtime/timer.h"

#include <errno.h>

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static int checks;
static int failed;

static void check(int ok, const char *what) {
    ++checks;
    if (!ok) {
        ++failed;
        printf("FAIL %s\n", what);
    }
}

static void sink(const char *line) {
    printf("log: %s\n", line);
}

/* ---- the loop ---- */

struct fired {
    int calls;
    int64_t expirations;
    uint64_t at_ms;
};

static int on_timer(int fd, uint32_t events, void *userdata) {
    struct fired *f = userdata;
    if ((events & INKWELL_LOOP_IN) != 0U) {
        const int64_t n = inkwell_timer_read(fd);
        if (n > 0) {
            f->calls++;
            f->expirations += n;
            f->at_ms = inkwell_time_monotonic_ms();
        }
    }
    return 0;
}

static void stop_later(void *arg) {
    vTaskDelay(pdMS_TO_TICKS(50));
    inkwell_loop_request_stop(arg);
    vTaskDelete(NULL);
}

static void check_loop(void) {
    static struct inkwell_loop loop;
    check(inkwell_loop_init(&loop) == 0, "the loop opens");

    /* A one-shot, on time, and once. */
    struct fired once = {0};
    const int t = inkwell_timer_open();
    check(t >= 0, "a timer opens");
    check(inkwell_loop_add_fd(&loop, t, INKWELL_LOOP_IN, on_timer, &once) == 0,
          "the loop watches a timer");
    const uint64_t armed = inkwell_time_monotonic_ms();
    check(inkwell_timer_arm_once(t, 30U) == 0, "a one-shot arms");
    (void)inkwell_loop_run(&loop, 200);
    check(once.calls == 1 && once.expirations == 1, "a one-shot fires once");
    check(once.at_ms - armed >= 29U && once.at_ms - armed < 60U, "a one-shot fires on time");

    /* Periodic, counted: ten periods of 10 ms in about 105 ms, whatever the dispatch batching. */
    struct fired every = {0};
    (void)inkwell_loop_update_fd(&loop, t, INKWELL_LOOP_IN);
    (void)inkwell_loop_remove_fd(&loop, t);
    check(inkwell_loop_add_fd(&loop, t, INKWELL_LOOP_IN, on_timer, &every) == 0,
          "a timer is watched again");
    check(inkwell_timer_arm_every(t, 10U) == 0, "a periodic timer arms");
    (void)inkwell_loop_run(&loop, 105);
    check(every.expirations >= 9 && every.expirations <= 11, "a periodic timer counts its periods");

    /* Disarmed, nothing - including an expiry that was pending when it was disarmed. */
    check(inkwell_timer_disarm(t) == 0, "a timer disarms");
    struct fired quiet = {0};
    (void)inkwell_loop_remove_fd(&loop, t);
    (void)inkwell_loop_add_fd(&loop, t, INKWELL_LOOP_IN, on_timer, &quiet);
    (void)inkwell_loop_run(&loop, 60);
    check(quiet.calls == 0, "a disarmed timer stays quiet");
    (void)inkwell_loop_remove_fd(&loop, t);
    inkwell_timer_close(t);

    /* Another task stops the loop through its wake, well inside the loop's own timeout. */
    const uint64_t start = inkwell_time_monotonic_ms();
    check(xTaskCreate(stop_later, "stopper", 2048, &loop, 5, NULL) == pdPASS, "a task starts");
    (void)inkwell_loop_run(&loop, 2000);
    const uint64_t took = inkwell_time_monotonic_ms() - start;
    check(loop.stop_requested && took >= 45U && took < 500U, "another task stops the loop");

    /* What ESP-IDF does not have refuses, rather than being missing. */
    struct inkwell_signals signals;
    check(inkwell_signals_init(&signals, &loop) == -ENOSYS, "signals refuse");
    inkwell_signals_shutdown(&signals);
    const struct inkwell_crash_config crash = {
        .dir = "/", .product = "check", .log_warning = "none"};
    check(inkwell_crash_install(&crash) == -ENOSYS, "the crash handler refuses");

    inkwell_loop_shutdown(&loop);
}

/* ---- every area links, and what ESP-IDF lacks refuses ---- */

static void check_areas(void) {
    check(!inkwell_tls_available(), "TLS reports itself unavailable");
    check(!inkwell_signature_available(), "signature checks report themselves unavailable");

    struct inkwell_serial_port_info ports[2];
    check(inkwell_serial_scan(ports, 2U) == 0U, "a serial scan finds nothing");
    check(inkwell_serial_open("/dev/ttyUSB0", 115200U) == -ENOSYS, "a serial port refuses");

    static struct inkwell_ble_central central;
    check(inkwell_ble_open(&central) < 0, "the BLE central refuses");

    static struct inkwell_loop loop;
    static struct inkwell_resolve resolve;
    check(inkwell_loop_init(&loop) == 0, "a second loop opens");
    (void)inkwell_resolve_init(&resolve, &loop);
    check(!inkwell_resolve_available(&resolve), "the resolver reports itself unavailable");
    inkwell_resolve_shutdown(&resolve);
    inkwell_loop_shutdown(&loop);

    struct inkwell_pcm_device pcm;
    check(inkwell_pcm_find_playback(&pcm) < 0, "PCM playback refuses");
    struct inkwell_netif_link links[1];
    check(inkwell_netif_links(links, 1U) < 0, "network interfaces refuse");
    check(inkwell_dm_remove("x") < 0, "the device mapper refuses");
    check(inkwell_local_connect("/x") < 0, "a local socket refuses");
    check(inkwell_usb_storage_claim("/dev/x") < 0, "USB storage refuses");
    check(inkwell_fd_shared_memory(64U) == -ENOSYS, "shared memory refuses");

    /* Linked, not called: what stands on lwIP's sockets. */
    static void (*const volatile linked[])(void) = {
        (void (*)(void))inkwell_tcp_connector_init, (void (*)(void))inkwell_stream_init,
        (void (*)(void))inkwell_fetch_init,         (void (*)(void))inkwell_mqtt_client_init,
        (void (*)(void))inkwell_tls_client_start,
    };
    size_t present = 0U;
    for (size_t i = 0U; i < sizeof linked / sizeof linked[0]; ++i) {
        present += linked[i] != NULL ? 1U : 0U;
    }
    check(present == sizeof linked / sizeof linked[0], "the socket areas link");
}

void app_main(void) {
    const uint64_t t0 = inkwell_time_monotonic_ms();
    vTaskDelay(pdMS_TO_TICKS(50));
    const uint64_t t1 = inkwell_time_monotonic_ms();
    check(t1 - t0 >= 40U && t1 - t0 < 1000U, "the monotonic clock advances with the scheduler");

    uint8_t a[32] = {0};
    uint8_t b[32] = {0};
    static const uint8_t zero[32];
    check(inkwell_random_bytes(a, sizeof a) == 0 && inkwell_random_bytes(b, sizeof b) == 0,
          "the random source answers");
    check(memcmp(a, zero, sizeof a) != 0 && memcmp(a, b, sizeof a) != 0,
          "two draws are neither zero nor equal");
    inkwell_wipe(a, sizeof a);
    check(memcmp(a, zero, sizeof a) == 0, "a wipe leaves zeros");

    /* A log line's timestamp is the platform's wall clock: the line is formed, not dropped. */
    inkwell_log_set_sink(sink);
    inkwell_log_info("check", "a line through the sink, at %d", 1);

    check(inkwell_version_compare("1.2.0", "1.10.0") < 0, "versions compare numerically");
    check(inkwell_version_is_prerelease("2.0.0-rc.1"), "a prerelease is one");

    char out[16];
    check(inkwell_str_copy(out, sizeof out, "ink") && strcmp(out, "ink") == 0, "a string copies");
    inkwell_env_set_prefix("INKWELL_CHECK");
    check(inkwell_env_int("NOT_SET", 0, 10, 7) == 7, "an unset knob takes its fallback");

    check_loop();
    check_areas();

    /* Said again every two seconds: the S3's USB console drops what is printed before a host
       has the port open, and a reset makes the host open it again. */
    for (;;) {
        printf("inkwell esp-idf: %d checks, %d failed\n", checks, failed);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
