cmake_minimum_required(VERSION 3.13)

include(pico_sdk_import.cmake)

project(picade-max-midi C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

pico_sdk_init()

add_executable(picade-max-midi
    main.cpp
    config.cpp
    engine.cpp
    sysex.cpp
    picade.cpp
    plasma.cpp
    storage.cpp
    usb_descriptors.c
)

target_include_directories(picade-max-midi PRIVATE ${CMAKE_CURRENT_LIST_DIR})
target_compile_options(picade-max-midi PRIVATE -Wall -Wextra)
target_link_libraries(picade-max-midi PRIVATE
    pico_stdlib pico_unique_id tinyusb_device
    hardware_dma hardware_flash hardware_pio hardware_pwm hardware_spi
)

pico_generate_pio_header(picade-max-midi ${CMAKE_CURRENT_LIST_DIR}/picade.pio)
# The default UART pins drive the button matrix.
pico_enable_stdio_uart(picade-max-midi 0)
pico_enable_stdio_usb(picade-max-midi 0)
pico_add_extra_outputs(picade-max-midi)
