/*
 * Every platform call base/ makes, through the base/ API that makes it: the clock, the random
 * source, the wall clock behind a log line's timestamp, and the parts of base/ that are plain C
 * but have only ever been compiled for a hosted system.
 */
#include "inkwell/base/env.h"
#include "inkwell/base/log.h"
#include "inkwell/base/random.h"
#include "inkwell/base/text.h"
#include "inkwell/base/time.h"
#include "inkwell/base/version.h"
#include "inkwell/base/wipe.h"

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

    /* Said again every two seconds: the S3's USB console drops what is printed before a host
       has the port open, and a reset makes the host open it again. */
    for (;;) {
        printf("inkwell esp-idf: %d checks, %d failed\n", checks, failed);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
