#pragma once

/*
 * An eventfd on ESP-IDF, for the wake and the timer: the one descriptor a FreeRTOS task can
 * signal and select() can wait on.
 *
 * ESP-IDF's eventfd lives in a VFS that has to be registered before the first one is made, and
 * the registration fixes how many can exist at once. inkwell registers it on first use, sized by
 * INKWELL_ESP_IDF_EVENTFDS: one for each loop's wake and one for each timer. A program that
 * registered the VFS itself keeps its own size, and inkwell's open fails with -EMFILE when that
 * size is spent.
 *
 * Two things differ from Linux, and the callers are written around them. A read never blocks
 * and always returns eight bytes - the counter, zero included - so zero is "nothing pending",
 * not an error. And the only flag is EFD_SUPPORT_ISR: there is no EFD_NONBLOCK to ask for,
 * because there is nothing to block on.
 */

#ifndef INKWELL_ESP_IDF_EVENTFDS
#define INKWELL_ESP_IDF_EVENTFDS 16
#endif

/* A new eventfd at zero, or a negative errno. */
int inkwell_esp_idf_eventfd_open(void);
