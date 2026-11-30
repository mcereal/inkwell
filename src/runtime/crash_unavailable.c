#include "crash_internal.h"

#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <unistd.h>

/*
 * The crash report where inkwell catches no crash: ESP-IDF, whose panic handler owns a fault -
 * it prints the backtrace on the console and can keep a core dump in flash - and which has no
 * signal to install a handler for. inkwell_crash_install() refuses, so no report is ever written,
 * and inkwell_crash_write_report() writes nothing.
 *
 * What still works is the half of crash_report.c that is bookkeeping: notes and the log tail are
 * kept, a report left by an earlier build can be found and discarded. The backend calls that
 * half makes are the plain POSIX ones, which ESP-IDF's VFS answers.
 */

ptrdiff_t inkwell_crash_internal_backend_write(int fd, const char *data, size_t len) {
    return (ptrdiff_t)write(fd, data, len);
}

bool inkwell_crash_internal_path_exists(const char *path) {
    struct stat info;
    return stat(path, &info) == 0;
}

int inkwell_crash_internal_unlink(const char *path) {
    return unlink(path);
}

int inkwell_crash_internal_discard_without_path(void) {
    return -EINVAL;
}

int inkwell_crash_install(const struct inkwell_crash_config *config) {
    return config == NULL ? -EINVAL : -ENOSYS;
}

void inkwell_crash_write_report(int fd, int signal_number) {
    (void)fd;
    (void)signal_number;
}
