# inkwell as an ESP-IDF component: what CMakeLists.txt does instead of the rest of itself when
# ESP-IDF's build includes it (ESP_PLATFORM is set). Put the repository under a project's
# components/ - a submodule named inkwell - and `REQUIRES inkwell`.
#
# base/ and runtime/: the leaves, over runtime/base_esp_idf.c, and the loop. The loop is select()
# over ESP-IDF's VFS; the wake is an eventfd and a timer is an eventfd an esp_timer writes to
# (loop.c, wake.c, timer.c say how). ESP-IDF has no signals, no child processes and its own panic
# handler, so those refuse, the same contract as any platform gap.
#
# Still not in the component: the areas that register on the loop - net/, ble/, io/ - and
# base/fd.c under them, which is sockets, mmap and AF_UNIX. They need their own ports, and until
# then a program that calls one fails to link.
#
# Built with inkwell's own warnings, as the host builds are, so ESP-IDF's -Werror=all is not the
# only thing holding the port to them - as gnu17, because the ESP-IDF headers the runtime
# includes (esp_timer.h, the eventfd VFS) use asm. The host builds hold the code to strict C17.
set(inkwell_root ${CMAKE_CURRENT_LIST_DIR}/..)
idf_component_register(
    SRCS
        ${inkwell_root}/src/base/env.c
        ${inkwell_root}/src/base/file.c
        ${inkwell_root}/src/base/log.c
        ${inkwell_root}/src/base/random.c
        ${inkwell_root}/src/base/record_file.c
        ${inkwell_root}/src/base/text.c
        ${inkwell_root}/src/base/time.c
        ${inkwell_root}/src/base/version.c
        ${inkwell_root}/src/base/wipe.c
        ${inkwell_root}/src/runtime/base_esp_idf.c
        ${inkwell_root}/src/runtime/child_unavailable.c
        ${inkwell_root}/src/runtime/crash_report.c
        ${inkwell_root}/src/runtime/crash_unavailable.c
        ${inkwell_root}/src/runtime/loop.c
        ${inkwell_root}/src/runtime/signals_unavailable.c
        ${inkwell_root}/src/runtime/timer.c
        ${inkwell_root}/src/runtime/wake.c
    INCLUDE_DIRS ${inkwell_root}/include
    PRIV_REQUIRES esp_timer esp_hw_support vfs)
target_compile_definitions(${COMPONENT_LIB} PUBLIC _POSIX_C_SOURCE=200809L _DEFAULT_SOURCE)
target_compile_options(${COMPONENT_LIB} PRIVATE
    -std=gnu17 -Wall -Wextra -Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes
    -Wformat=2)
