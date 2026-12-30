#include "radio.h"

#include <furi.h>
#include <furi_hal.h>
#include <lib/subghz/devices/devices.h>
#include <lib/subghz/devices/cc1101_int/cc1101_int_interconnect.h>

#define TAG "rf"

#define STEPS_PER_MHZ 2 // 500 kHz steps, seen through a 650 kHz wide filter
#define SETTLE_MS     2 // for the signal strength reading after each hop
// The firmware's USB console holds only 192 bytes and blocks the whole log when it is
// full, which froze the Flipper with one long line per band. So each line is short,
// and about 100 ms of listening between lines lets it drain.
#define LINE_MHZ      20

typedef struct {
    uint16_t from_mhz;
    uint16_t to_mhz;
} Band;

// What the CC1101 can tune. Readers of the log have the same table.
static const Band bands[] = {{300, 348}, {387, 464}, {779, 928}};

struct Radio {
    FuriThread* thread;
    volatile bool stop;
    char hex[LINE_MHZ * 2 + 1];
};

// One byte per MHz: (dBm + 128) * 2, the strongest of its steps.
static uint8_t radio_listen(const SubGhzDevice* device, uint16_t mhz) {
    float best = -128.0f;
    for(size_t s = 0; s < STEPS_PER_MHZ; s++) {
        uint32_t hz = mhz * 1000000UL + (2 * s + 1) * 1000000UL / (2 * STEPS_PER_MHZ);
        subghz_devices_idle(device);
        subghz_devices_set_frequency(device, hz);
        subghz_devices_set_rx(device);
        furi_delay_ms(SETTLE_MS);
        float rssi = subghz_devices_get_rssi(device);
        if(rssi > best) best = rssi;
    }
    return (uint8_t)CLAMP((best + 128.0f) * 2.0f, 255.0f, 0.0f);
}

static int32_t radio_thread(void* context) {
    Radio* radio = context;

    subghz_devices_init();
    const SubGhzDevice* device = subghz_devices_get_by_name(SUBGHZ_DEVICE_CC1101_INT_NAME);
    // The built-in radio takes no begin or end, those are for plug-in modules.
    if(device) {
        subghz_devices_reset(device);
        subghz_devices_idle(device);
        subghz_devices_load_preset(device, FuriHalSubGhzPresetOok650Async, NULL);

        while(!radio->stop) {
            for(size_t b = 0; b < COUNT_OF(bands) && !radio->stop; b++) {
                const Band* band = &bands[b];
                for(uint16_t from = band->from_mhz; from < band->to_mhz && !radio->stop;
                    from += LINE_MHZ) {
                    uint16_t to = MIN(from + LINE_MHZ, band->to_mhz);
                    size_t n = 0;
                    for(uint16_t mhz = from; mhz < to; mhz++) {
                        n += snprintf(
                            radio->hex + n,
                            sizeof(radio->hex) - n,
                            "%02x",
                            radio_listen(device, mhz));
                    }
                    FURI_LOG_I(TAG, "%u=%s", from, radio->hex);
                }
            }
        }

        subghz_devices_idle(device);
        subghz_devices_sleep(device);
    } else {
        FURI_LOG_E(TAG, "No radio");
    }
    subghz_devices_deinit();
    return 0;
}

Radio* radio_start(void) {
    Radio* radio = malloc(sizeof(Radio));
    radio->thread = furi_thread_alloc_ex("Radio", 2048, radio_thread, radio);
    // Above the app: the firmware restarts the Flipper when a radio step takes over
    // 10 ms, so nothing slow may hold it up. It sleeps for most of each step.
    furi_thread_set_priority(radio->thread, FuriThreadPriorityHigh);
    furi_thread_start(radio->thread);
    return radio;
}

void radio_stop(Radio* radio) {
    radio->stop = true;
    furi_thread_join(radio->thread);
    furi_thread_free(radio->thread);
    free(radio);
}
