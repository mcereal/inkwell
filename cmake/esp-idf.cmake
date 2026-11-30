# inkwell as an ESP-IDF component: what CMakeLists.txt does instead of the rest of itself when
# ESP-IDF's build includes it (ESP_PLATFORM is set). Put the repository under a project's
# components/ - a submodule named inkwell - and `REQUIRES inkwell`.
#
# Every area, as on any other system: where ESP-IDF has a backend the component compiles it, and
# where it has none the area compiles its <name>_unavailable.c, so every header links and every
# call reports itself unavailable at run time (AGENTS.md, "a platform gap refuses"). A program
# built on inkwell therefore builds for ESP-IDF unchanged and asks at run time what it can do.
#
#   base/      the leaves, over runtime/base_esp_idf.c; base/fd.c over lwIP's sockets
#   runtime/   select() over ESP-IDF's VFS, an eventfd wake, timers that are an eventfd an
#              esp_timer writes (loop.c, wake.c, timer.c); no signals, no child processes and
#              ESP-IDF's own panic handler, so those three refuse
#   codec/     all of it - bytes in, bytes out - but signature checks, which are Mbed TLS's
#   net/       lwIP's sockets for TCP, the stream and what stands on them; no resolver yet (the
#              forked child has no ESP-IDF form), no TLS (inkwell's Mbed TLS is not built here),
#              no AF_UNIX
#   ble/       no central (ble/none.c)
#   io/        nothing a microcontroller has: serial, USB storage, kernel events, PCM, network
#              interfaces, partitions and the device mapper all refuse
#
# Built with inkwell's own warnings, as the host builds are, so ESP-IDF's -Werror=all is not the
# only thing holding the port to them - as gnu17, because the ESP-IDF headers the runtime
# includes (esp_timer.h, the eventfd VFS) use asm. The host builds hold the code to strict C17.
set(inkwell_root ${CMAKE_CURRENT_LIST_DIR}/..)
set(w ${inkwell_root}/src)
idf_component_register(
    SRCS
        ${w}/base/env.c ${w}/base/fd.c ${w}/base/file.c ${w}/base/log.c ${w}/base/random.c
        ${w}/base/record_file.c ${w}/base/text.c ${w}/base/time.c ${w}/base/version.c
        ${w}/base/wipe.c
        ${w}/runtime/base_esp_idf.c ${w}/runtime/child_unavailable.c ${w}/runtime/crash_report.c
        ${w}/runtime/crash_unavailable.c ${w}/runtime/loop.c ${w}/runtime/signals_unavailable.c
        ${w}/runtime/timer.c ${w}/runtime/wake.c
        ${w}/codec/base64.c ${w}/codec/deflate.c ${w}/codec/dhcp.c ${w}/codec/esp_image.c
        ${w}/codec/esp_rom.c ${w}/codec/fields.c ${w}/codec/frame.c ${w}/codec/http.c
        ${w}/codec/inflate.c ${w}/codec/json.c ${w}/codec/kdf.c ${w}/codec/md5.c ${w}/codec/mqtt.c
        ${w}/codec/png.c ${w}/codec/png_encode.c ${w}/codec/sha256.c
        ${w}/codec/signature_unavailable.c ${w}/codec/uf2.c ${w}/codec/wav.c ${w}/codec/wuffs.c
        ${w}/codec/zip.c
        ${w}/net/dhcp.c ${w}/net/fetch.c ${w}/net/local_unavailable.c ${w}/net/mqtt.c
        ${w}/net/mqtt_address.c ${w}/net/probe.c ${w}/net/reason.c ${w}/net/resolve_unavailable.c
        ${w}/net/stream.c ${w}/net/tcp.c ${w}/net/tls.c ${w}/net/zip_fetch.c
        ${w}/ble/central.c ${w}/ble/hci.c ${w}/ble/none.c
        ${w}/io/serial_unavailable.c ${w}/io/usb_storage_unavailable.c ${w}/io/uevent.c
        ${w}/io/uevent_unavailable.c ${w}/io/pcm.c ${w}/io/pcm_unavailable.c
        ${w}/io/netif_unavailable.c ${w}/io/block.c ${w}/io/block_unavailable.c ${w}/io/dm.c
        ${w}/io/dm_unavailable.c
    INCLUDE_DIRS ${inkwell_root}/include
    PRIV_INCLUDE_DIRS ${inkwell_root}/third_party/wuffs ${inkwell_root}/third_party/wuffs-config
    PRIV_REQUIRES esp_timer esp_hw_support vfs lwip)
target_compile_definitions(${COMPONENT_LIB} PUBLIC _POSIX_C_SOURCE=200809L _DEFAULT_SOURCE
                                                   INKWELL_BLE_BACKEND_none)
target_compile_options(${COMPONENT_LIB} PRIVATE
    -std=gnu17 -Wall -Wextra -Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes
    -Wformat=2)
set_source_files_properties(${w}/codec/wuffs.c PROPERTIES COMPILE_OPTIONS "-w")
# Warnings as errors only where asked - tests/esp-idf asks, so CI fails on a new one - rather than
# in every project that takes the component, whose compiler may be newer than this file.
if(INKWELL_WERROR)
    target_compile_options(${COMPONENT_LIB} PRIVATE -Werror)
endif()
