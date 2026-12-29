#pragma once

// Listens (never transmits) across the Flipper's three sub-GHz bands and logs the
// signal strength at each MHz, for a waterfall on whatever reads the USB log.
typedef struct Radio Radio;

Radio* radio_start(void);
void radio_stop(Radio* radio);
