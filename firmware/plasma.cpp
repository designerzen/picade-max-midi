#include "plasma.hpp"

#include "hardware/dma.h"
#include "hardware/irq.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

// Continuous APA102 output from Pimoroni's picade-max-input.

namespace {
constexpr uint PLASMA_CLOCK = 22;
constexpr uint PLASMA_DATA = 23;
constexpr uint8_t APA102_SOF = 0b11100000;

uint8_t led_buffer[LIGHT_COUNT * LEDS_PER_LIGHT * 4];
const uint8_t apa102_sof[8] = {0};
const uint8_t apa102_eof[8] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

uint spi_channel;

void dma_handler() {
    if (dma_irqn_get_channel_status(0, spi_channel)) {
        dma_irqn_acknowledge_channel(0, spi_channel);
        spi_write_blocking(spi0, apa102_eof, sizeof(apa102_eof));
        spi_write_blocking(spi0, apa102_sof, sizeof(apa102_sof));
        dma_channel_set_read_addr(spi_channel, led_buffer, true);
    }
}
} // namespace

void plasma_show(const LightFrame &frame) {
    uint8_t *out = led_buffer;
    for (const Rgb &light : frame.lights) {
        for (uint8_t i = 0; i < LEDS_PER_LIGHT; i++) {
            *out++ = APA102_SOF | frame.brightness;
            *out++ = light.b;
            *out++ = light.g;
            *out++ = light.r;
        }
    }
}

void plasma_init() {
    plasma_show({});

    spi_init(spi0, 2 * 1000 * 1000);
    gpio_set_function(PLASMA_CLOCK, GPIO_FUNC_SPI);
    gpio_set_function(PLASMA_DATA, GPIO_FUNC_SPI);
    spi_write_blocking(spi0, apa102_sof, sizeof(apa102_sof));

    spi_channel = dma_claim_unused_channel(true);
    dma_channel_config config = dma_channel_get_default_config(spi_channel);
    channel_config_set_transfer_data_size(&config, DMA_SIZE_8);
    channel_config_set_dreq(&config, spi_get_dreq(spi0, true));
    channel_config_set_write_increment(&config, false);

    dma_channel_set_irq0_enabled(spi_channel, true);
    irq_set_exclusive_handler(DMA_IRQ_0, dma_handler);
    irq_set_enabled(DMA_IRQ_0, true);

    dma_channel_configure(spi_channel, &config,
        &spi_get_hw(spi0)->dr, led_buffer, sizeof(led_buffer), true);
}
