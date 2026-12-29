# SCD41 CO2 sensor for Flipper Zero

Shows live CO2, temperature and humidity from an SCD41, with a CO2 graph. It keeps
measuring until you exit, and restarts the sensor by itself if readings stop.

- OK (short press): turn the always-on screen light off or back on
- Back (hold): exit

## Wiring

Unplug USB before wiring.

| Adafruit SCD-4x | Wire color | Flipper GPIO pin |
| --- | --- | --- |
| VIN | Red | Pin 9 (3V3) |
| GND | Black | Pin 18 (GND) |
| SDA | Blue | Pin 15 (C1) |
| SCL | Yellow | Pin 16 (C0) |

## Build and run

Close qFlipper first; it holds the serial port.

    pip install ufbt
    ufbt update --channel=release
    ufbt launch

If the Flipper says the app is outdated, its firmware changed since the last build.
Run the three commands again. The built app is `dist/scd41_sensor.fap`.

## Radio sweeps

While the app runs it also listens (never transmits) across 300 to 348, 387 to 464 and 779 to 928 MHz and logs the strongest signal in each MHz, about one full sweep every 3 seconds:

```
[rf] <first MHz>=<two hex digits per MHz, (dBm + 128) * 2>
```
