#include "../base/platform.h"

/*
 * The base leaves' OS services on ESP-IDF: a FreeRTOS microcontroller, not a kernel.
 *
 * ESP-IDF's newlib routes open(), pread(), fsync(), opendir() and the rest through its VFS, so the
 * file calls are the POSIX ones, answering for whatever filesystem the program mounted (FAT,
 * LittleFS, SPIFFS) and failing with ENOENT where it mounted none. What differs from
 * base_posix.c is what a microcontroller has instead: esp_timer for the monotonic clock, the
 * chip's random number generator, no O_CLOEXEC because nothing is ever exec'd, and no directory
 * to fsync.
 */

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "esp_random.h"
#include "esp_timer.h"

uint64_t inkwell_platform_monotonic_ms(void) {
    return (uint64_t)esp_timer_get_time() / 1000U;
}

int inkwell_platform_random(void *out, size_t len) {
    /* The hardware generator. It is a true random source only while the RF subsystem (Wi-Fi or
       Bluetooth) or the bootloader's entropy source is on - Espressif's documentation for
       esp_random() - and a pseudo-random one seeded from it otherwise. A program that makes keys
       with no radio running should turn on bootloader_random_enable() first. */
    esp_fill_random(out, len);
    return 0;
}

bool inkwell_platform_utc_time(time_t epoch, struct tm *out) {
    return gmtime_r(&epoch, out) != NULL;
}

int inkwell_platform_wall_time(struct timespec *out) {
    return clock_gettime(CLOCK_REALTIME, out) == 0 ? 0 : -errno;
}

int inkwell_platform_file_open_rw(const char *path) {
    return open(path, O_RDWR);
}

ssize_t inkwell_platform_file_read_at(int fd, void *buffer, size_t count, off_t offset) {
    return pread(fd, buffer, count, offset);
}

ssize_t inkwell_platform_file_write_at(int fd, const void *buffer, size_t count, off_t offset) {
    return pwrite(fd, buffer, count, offset);
}

int inkwell_platform_file_truncate(int fd, off_t length) {
    return ftruncate(fd, length);
}

int inkwell_platform_file_close(int fd) {
    return close(fd);
}

int inkwell_platform_file_sync(int fd) {
    return fsync(fd);
}

int inkwell_platform_file_stream_fd(FILE *file) {
    return fileno(file);
}

int inkwell_platform_file_replace(const char *temp, const char *path, bool sync_data) {
    (void)sync_data;
    return rename(temp, path);
}

int inkwell_platform_parent_sync(const char *path) {
    /* FAT and LittleFS under ESP-IDF's VFS have no directory to open and sync: a rename is
       committed by the filesystem itself, and the file's own fsync() is what there is. */
    (void)path;
    return 0;
}

int inkwell_platform_dir_make(const char *path) {
    return mkdir(path, 0700);
}

bool inkwell_platform_is_dir(const char *path) {
    struct stat info;
    return stat(path, &info) == 0 && S_ISDIR(info.st_mode);
}

int inkwell_platform_dir_list(const char *dir, void (*visit)(void *context, const char *name),
                              void *context) {
    DIR *handle = opendir(dir);
    if (handle == NULL) {
        return -errno;
    }
    int result = 0;
    for (;;) {
        /* Cleared before every call, as in base_posix.c: only errno tells the end from a
           failure, and a visitor may have left one behind. */
        errno = 0;
        const struct dirent *entry = readdir(handle);
        if (entry == NULL) {
            result = errno != 0 ? -errno : 0;
            break;
        }
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        visit(context, entry->d_name);
    }
    closedir(handle);
    return result;
}

/* ---- the eventfd the wake and the timer are made of (esp_idf_eventfd.h) ---------------------- */

#include "esp_idf_eventfd.h"

#include "esp_vfs_eventfd.h"

int inkwell_esp_idf_eventfd_open(void) {
    /* Registered once, on first use. The loop is one task, so this is not raced; a program that
       registered the VFS itself gets ESP_ERR_INVALID_STATE here, and its registration stands. */
    static bool registered;
    if (!registered) {
        const esp_vfs_eventfd_config_t config = {.max_fds = INKWELL_ESP_IDF_EVENTFDS};
        const esp_err_t err = esp_vfs_eventfd_register(&config);
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
            return err == ESP_ERR_NO_MEM ? -ENOMEM : -EIO;
        }
        registered = true;
    }
    /* With every slot the registration allowed in use, ESP-IDF's eventfd() returns -1 and leaves
       errno as it found it; cleared first, so that case reads as the full table it is. */
    errno = 0;
    const int fd = eventfd(0, 0);
    if (fd < 0) {
        return errno != 0 ? -errno : -EMFILE;
    }
    return fd;
}
