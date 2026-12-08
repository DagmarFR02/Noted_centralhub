# Homebody – expanded LVGL prototype

An offline, touch-operated prototype for the Jingcai ESP32-8048S070C 800x480 display.

## Included

- Home overview with Milo, mailbox, bottle crate and waste-container cards.
- Detail pages for each station.
- Mail collection and bottle-return actions, including demo reset.
- Milo feeding and walking toggles.
- Waste-bin type visibility and GFT curb-position toggle.
- Activity page with All / Home / Milo filter controls and a latest-event entry.
- Settings for English/Dutch, light/dark appearance, in-app alert toggle, demo household-member count, and enabling/disabling the four stations.
- All demo data is local in RAM; no Wi-Fi is required.

## Important prototype notes

- Sensor values, battery level, timestamps and waste-collection dates are sample values.
- Changes last until the board restarts. Persistent storage has not been added.
- The household-member control is a simple demo counter, not real account/invitation management.
- The text-size control cycles through labels as a placeholder; this build currently uses the Montserrat 14 font throughout to match the available LVGL font configuration.
- Login, cloud sync, real notifications, calendar integration and physical sensors are not implemented.

## Build and upload

1. Open this folder in VS Code with PlatformIO.
2. Select environment `esp32s3box` (the board profile used by the existing working starter project).
3. Build first. If it succeeds, connect the display and use PlatformIO **Upload**.
4. The project uses the existing `src/display.h` display/touch configuration and the dependencies in `platformio.ini`.

If you previously changed the working display configuration locally, keep your known-good `src/display.h` rather than overwriting it with another copy.
