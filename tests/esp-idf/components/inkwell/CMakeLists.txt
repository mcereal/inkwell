# The repository itself, as the component a project gets by putting inkwell under components/.
# A wrapper rather than the repository root, because ESP-IDF names a component after its
# directory and a checkout's directory is not always called inkwell.
include(${CMAKE_CURRENT_LIST_DIR}/../../../../cmake/esp-idf.cmake)
