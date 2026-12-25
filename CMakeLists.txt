cmake_minimum_required(VERSION 3.22)
project(InfiniteCollapse LANGUAGES C CXX)

set(JUCE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/JUCE" CACHE PATH "JUCE 9.0.7 checkout")
if(NOT EXISTS "${JUCE_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "Clone JUCE 9.0.7 into JUCE/ or provide -DJUCE_SOURCE_DIR=<path>")
endif()
add_subdirectory("${JUCE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
add_subdirectory(effect_plugins/InfiniteCollapseDelay)