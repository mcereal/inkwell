#include "inkwell/runtime/signals.h"

#include <errno.h>
#include <stddef.h>

/* ESP-IDF has no signals: nothing outside the program asks it to stop, and a FreeRTOS task that
 * should end is told so by whatever started it. So there is nothing to turn into a loop event,
 * and init refuses; a program that asks the loop to stop does so with
 * inkwell_loop_request_stop(), as it would from a signal. */
int inkwell_signals_init(struct inkwell_signals *signals, struct inkwell_loop *loop) {
    if (signals == NULL || loop == NULL) {
        return -EINVAL;
    }
    signals->loop = loop;
    signals->fd = -1;
    return -ENOSYS;
}

void inkwell_signals_shutdown(struct inkwell_signals *signals) {
    if (signals != NULL) {
        signals->loop = NULL;
        signals->fd = -1;
    }
}
