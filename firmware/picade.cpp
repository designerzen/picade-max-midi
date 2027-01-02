#include "picade.hpp"

#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/pio.h"
#include "pico/stdlib.h"
#include "picade.pio.h"

// Matrix scan and encoder decoding from picade-max-input-utils, itself based
// on Pimoroni's picade-max-input.

namespace {
constexpr uint MUX_FIRST_PIN = 0;
constexpr uint MUX_PIN_COUNT = 5;
constexpr uint INPUT_FIRST_PIN = 5;
constexpr uint INPUT_PIN_COUNT = 8;

// Measured on a board: the header's ADC labels are one lower than the RP2040's
// ADC channels.
constexpr uint ENCODER_PUSH_PIN = 29;  // Labelled ADC2
constexpr uint ENCODER_A_PIN = 28;     // Labelled ADC1
constexpr uint ENCODER_B_PIN = 27;     // Labelled ADC0

constexpr int8_t ENCODER_TRANSITIONS[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0,
};
constexpr int TRANSITIONS_PER_DETENT = 4;

constexpr uint SCAN_BYTES = 5;
constexpr uint DEBOUNCE_MS = 5;

volatile uint8_t scan_data[8] __attribute__((aligned(8))) = {0};
// 5 bytes of input + 3 dummy bytes. DMA reads this continuously, so it has to
// be in RAM: flash is unreadable while the configuration is being saved.
volatile uint32_t transfer_count = 8;

uint8_t read_encoder_phase() {
    return (gpio_get(ENCODER_A_PIN) << 1) | gpio_get(ENCODER_B_PIN);
}

void setup_input(uint pin, bool pull_up) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_set_pulls(pin, pull_up, !pull_up);
}
} // namespace

void picade_init() {
    PIO pio = pio0;
    const uint sm = 0;

    for (uint i = 0; i < INPUT_PIN_COUNT; i++) setup_input(INPUT_FIRST_PIN + i, false);
    for (uint i = 0; i < MUX_PIN_COUNT; i++) pio_gpio_init(pio, MUX_FIRST_PIN + i);

    // The encoder is passive and connects each signal to ground, so it needs
    // pull-ups and must not be wired to the adjacent 3V3 pin.
    setup_input(ENCODER_PUSH_PIN, true);
    setup_input(ENCODER_B_PIN, true);
    setup_input(ENCODER_A_PIN, true);

    pio_sm_claim(pio, sm);
    const uint offset = pio_add_program(pio, &picade_scan_program);

    pio_sm_config config = picade_scan_program_get_default_config(offset);
    sm_config_set_fifo_join(&config, PIO_FIFO_JOIN_RX);
    sm_config_set_in_pins(&config, INPUT_FIRST_PIN);
    sm_config_set_sideset_pins(&config, MUX_FIRST_PIN);
    sm_config_set_clkdiv(&config, clock_get_hz(clk_sys) / 30000);
    sm_config_set_in_shift(&config, false, true, 8);

    pio_sm_set_consecutive_pindirs(pio, sm, INPUT_FIRST_PIN, INPUT_PIN_COUNT, false);
    pio_sm_set_consecutive_pindirs(pio, sm, MUX_FIRST_PIN, MUX_PIN_COUNT, true);
    pio_sm_init(pio, sm, offset, &config);

    // One channel copies scans into a ring; the other restarts it forever.
    const uint control_channel = dma_claim_unused_channel(true);
    const uint data_channel = dma_claim_unused_channel(true);

    dma_channel_config control_config = dma_channel_get_default_config(control_channel);
    channel_config_set_transfer_data_size(&control_config, DMA_SIZE_32);
    channel_config_set_read_increment(&control_config, false);
    channel_config_set_write_increment(&control_config, false);
    dma_channel_configure(control_channel, &control_config,
        &dma_hw->ch[data_channel].al1_transfer_count_trig, &transfer_count, 1, false);

    dma_channel_config data_config = dma_channel_get_default_config(data_channel);
    channel_config_set_transfer_data_size(&data_config, DMA_SIZE_8);
    channel_config_set_read_increment(&data_config, false);
    channel_config_set_write_increment(&data_config, true);
    channel_config_set_ring(&data_config, true, 3);  // Wrap at 8 bytes
    channel_config_set_dreq(&data_config, pio_get_dreq(pio, sm, false));
    channel_config_set_chain_to(&data_config, control_channel);
    dma_channel_configure(data_channel, &data_config,
        scan_data, &pio->rxf[sm], transfer_count, true);

    pio_sm_set_enabled(pio, sm, true);
}

// Asymmetric debounce: requires 2 consecutive 1 ms scans to confirm a press
// (eliminates 1 ms EMI / loose-wire glitches while keeping latency < 2 ms),
// and 5 consecutive low scans to confirm a release.
uint64_t picade_read_buttons() {
    static uint64_t history[DEBOUNCE_MS] = {0};
    static uint index = 0;
    static uint64_t debounced = 0;

    uint64_t scan = 0;
    for (uint i = 0; i < SCAN_BYTES; i++) scan |= uint64_t(scan_data[i]) << (i * 8);
    const uint prev = (index + DEBOUNCE_MS - 1) % DEBOUNCE_MS;
    history[index] = scan;
    const uint64_t press_confirm = history[index] & history[prev];
    index = (index + 1) % DEBOUNCE_MS;

    uint64_t release_mask = 0;
    for (uint64_t entry : history) release_mask |= entry;
    debounced = (debounced & release_mask) | press_confirm;
    return debounced;
}

int picade_read_encoder() {
    static uint8_t previous = read_encoder_phase();
    static int count = 0;

    const uint8_t current = read_encoder_phase();
    if (current == previous) return 0;

    const int8_t transition = ENCODER_TRANSITIONS[(previous << 2) | current];
    previous = current;

    // A diagonal jump means a phase was missed. Discard the partial detent
    // rather than inventing a turn in either direction.
    count = transition == 0 ? 0 : count + transition;

    if (count >= TRANSITIONS_PER_DETENT) { count = 0; return 1; }
    if (count <= -TRANSITIONS_PER_DETENT) { count = 0; return -1; }
    return 0;
}

bool picade_read_push() {
    static uint level = 0;
    static bool pressed = false;

    if (!gpio_get(ENCODER_PUSH_PIN)) {
        if (level < DEBOUNCE_MS) level++;
    } else if (level > 0) {
        level--;
    }
    if (level == DEBOUNCE_MS) pressed = true;
    if (level == 0) pressed = false;
    return pressed;
}
