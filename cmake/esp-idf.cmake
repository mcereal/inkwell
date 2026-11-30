# inkwell as an ESP-IDF component: what CMakeLists.txt does instead of the rest of itself when
# ESP-IDF's build includes it (ESP_PLATFORM is set). Put the repository under a project's
# components/ - a submodule named inkwell - and `REQUIRES inkwell`.
#
# base/ only: the leaves, with runtime/base_esp_idf.c under them. This is a partial port, not a
# fourth system yet. The loop is epoll, kqueue or waitable handles, and every area above it
# registers on the loop, so none of them compiles here until runtime/ has a FreeRTOS backend;
# they are left out of the component rather than stubbed, and a program that calls one fails to
# link. base/fd.c goes with them: it is sockets, mmap and AF_UNIX, and belongs to the loop's
# port.
#
# Built with inkwell's own warnings, as the host builds are, so ESP-IDF's -Werror=all is not the
# only thing holding the port to them.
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
    INCLUDE_DIRS ${inkwell_root}/include
    PRIV_REQUIRES esp_timer esp_hw_support)
target_compile_definitions(${COMPONENT_LIB} PUBLIC _POSIX_C_SOURCE=200809L _DEFAULT_SOURCE)
target_compile_options(${COMPONENT_LIB} PRIVATE
    -std=c17 -Wall -Wextra -Wconversion -Wshadow -Wstrict-prototypes -Wmissing-prototypes
    -Wformat=2)
