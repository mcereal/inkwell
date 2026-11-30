#include "inkwell/io/serial.h"

#include <errno.h>
#include <stddef.h>

/*
 * Serial ports where there are none to enumerate: ESP-IDF, whose UARTs are the chip's own pins
 * rather than USB devices a system finds, and whose USB is the chip's console. A scan finds
 * nothing and every call that needs a port refuses with -ENOSYS, so a program that offers serial
 * ports offers none here rather than failing to link.
 *
 * The mock is a host-test seam and has nothing to stand in for here: it records nothing and every
 * count is zero.
 */

size_t inkwell_serial_scan(struct inkwell_serial_port_info *out, size_t capacity) {
    (void)out;
    (void)capacity;
    return 0U;
}

int inkwell_serial_bind(struct inkwell_serial_port_info *port) {
    return port == NULL ? -EINVAL : -ENOSYS;
}

int inkwell_serial_set_line_state(const struct inkwell_serial_port_info *port, bool dtr, bool rts) {
    (void)dtr;
    (void)rts;
    return port == NULL ? -EINVAL : -ENOSYS;
}

int inkwell_serial_set_line_coding(const struct inkwell_serial_port_info *port, unsigned baud) {
    (void)baud;
    return port == NULL ? -EINVAL : -ENOSYS;
}

int inkwell_serial_open(const char *path, unsigned baud) {
    (void)baud;
    return path == NULL ? -EINVAL : -ENOSYS;
}

void inkwell_serial_close(int fd) {
    (void)fd;
}

int inkwell_serial_set_dtr(int fd, bool on) {
    (void)fd;
    (void)on;
    return -ENOSYS;
}

int inkwell_serial_set_lines(int fd, bool dtr, bool rts) {
    (void)fd;
    (void)dtr;
    (void)rts;
    return -ENOSYS;
}

int inkwell_serial_set_baud(int fd, unsigned baud) {
    (void)fd;
    (void)baud;
    return -ENOSYS;
}

void inkwell_serial_set_sysfs_root(const char *root) {
    (void)root;
}

void inkwell_serial_mock_enable(const struct inkwell_serial_mock_config *config) {
    (void)config;
}

void inkwell_serial_mock_disable(void) {}

size_t inkwell_serial_mock_bind_calls(void) {
    return 0U;
}

size_t inkwell_serial_mock_line_state_calls(void) {
    return 0U;
}

size_t inkwell_serial_mock_line_state(bool *dtr, bool *rts, bool *after_coding) {
    if (dtr != NULL) {
        *dtr = false;
    }
    if (rts != NULL) {
        *rts = false;
    }
    if (after_coding != NULL) {
        *after_coding = false;
    }
    return 0U;
}

size_t inkwell_serial_mock_line_coding(unsigned *baud) {
    if (baud != NULL) {
        *baud = 0U;
    }
    return 0U;
}

size_t inkwell_serial_mock_lines_calls(bool *dtr, bool *rts) {
    if (dtr != NULL) {
        *dtr = false;
    }
    if (rts != NULL) {
        *rts = false;
    }
    return 0U;
}

unsigned inkwell_serial_mock_baud(void) {
    return 0U;
}
