cmake_minimum_required(VERSION 3.13)

# Needs the PICO_SDK_PATH environment variable on the first run.
set(PICO_BOARD pimoroni_badger2040)
set(PICO_SDK_PATH $ENV{PICO_SDK_PATH} CACHE PATH "Pico SDK")  # remembered for re-runs
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(ereader C CXX ASM)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # build/compile_commands.json for clangd
pico_sdk_init()

add_executable(main
    main.cpp
    book.cpp
    battery.cpp
    status.cpp
    icons.cpp
    font.cpp
    page.cpp
    storage.cpp
    vendor/pimoroni/drivers/uc8151_legacy/uc8151_legacy.cpp
)
target_include_directories(main PRIVATE . vendor/pimoroni)
target_link_libraries(main pico_stdlib hardware_spi hardware_flash hardware_watchdog hardware_adc)

# Fails the build if the program grows into the book area (see flash_check.ld).
target_link_options(main PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/flash_check.ld)

pico_add_extra_outputs(main)
