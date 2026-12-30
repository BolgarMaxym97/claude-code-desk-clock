# Hardware

Tested with the AliExpress "Smart weather clock" cube (~5 cm, GeekMagic SmallTV look-alike) whose stock firmware is
"SD PRO" (v1.1.x). Clocks from other sellers that look the same often use the same board. If yours has the same
chips and pins, it will very likely work. Other variants are untested; try them at your own risk.

| Part | Detail |
|---|---|
| MCU | ESP-12F module (ESP8266, 4 MB flash) |
| Screen | 1.54" IPS 240×240, ST7789, no CS line |
| Screen pins | MOSI 13, SCLK 14, DC 0, RST 2, SPI mode 3 |
| Backlight | GPIO 5, active-low PWM |
| USB | Power only (the USB-serial chip is not fitted), so the firmware is installed over Wi-Fi |

**How to check your clock:** it should have a web page with a firmware update (OTA) section that accepts `.bin`
files. If the screen stays black after the update but the clock still shows up on your network, the screen wiring
is different. Write down the board markings and open an issue.

## GeekMagic SmallTV-Ultra (experimental)

Same module, screen and pins, according to other open-source firmwares for it; not yet confirmed with this one. The
differences are in the stock firmware (checked with Ultra-V9.0.50):

- It uses the "4M3M" layout: 1 MB for the application, so its updater accepts at most about 530 KB and answers
  `ERROR[4]: Not Enough Space` to the regular file. `Ultra_claude-clock-vX.Y.Z.bin` is gzipped; the bootloader already
  on the clock unpacks it.
- Its file system covers the whole data area, including the 4 sectors described below. The Ultra build erases
  those of the 4 that hold stock data, once, at the first start.

This file is only for the first install. Later updates are the regular ones (`claude-clock update`).

## SDC2 board (in testing)

Some clocks in the same case have an ESP32-C2 (the chip is marked `ESP8684`) instead of the ESP-12F module. Their stock
update page only accepts files whose name starts with `SDC2`, and their setup Wi-Fi may be called `esp32c2-…`. The
release files are built for the ESP8266 and cannot run there. Don't rename a file to get it past the update page.

[garmck](https://github.com/garmck) ported the firmware to this board (`pio run -e sdc2`), and it runs on their clock.
It is not in the releases yet: updating over Wi-Fi still has to be tested
([issue #1](https://github.com/BolgarMaxym97/claude-code-desk-clock/issues/1)).

| Part | Detail |
|---|---|
| MCU | ESP8684H (ESP32-C2), 4 MB flash inside, 26 MHz crystal |
| Screen | the same ST7789; MOSI 2, SCLK 1, DC 0, RST 3, SPI mode 3 |
| Backlight | GPIO 5, active-low PWM |
| USB | Power only |

The stock update slots are 768 KB and this firmware is about 1.5 MB, so the first install needs a **3.3 V** USB-serial
adapter and the 6 holes on the back, labelled `TX TX 3V3 E 9 G`:

1. Connect the first `TX` (it is the chip's RX) to the adapter's TX, the second `TX` to its RX, and `G` to GND. Leave
   `3V3` unconnected and power the clock from USB-C.
2. Hold `9` to `G`, touch `E` to `G` for a moment, then release `9`: the chip is in download mode.
3. Back up the stock firmware, it is the only way back. The file has your Wi-Fi password, so don't share it.
   `esptool --chip esp32c2 --port <port> read-flash 0 0x400000 stock_sdc2.bin`
4. Enter download mode again and write the clean-install image:
   `esptool --chip esp32c2 --port <port> write-flash 0 firmware.factory.bin`

It replaces the partition table and clears the stock Wi-Fi settings. This firmware then keeps its Wi-Fi and settings in
the `nvs` partition.

## Flash layout (what the firmware touches)

The stock firmware uses the "4M2M" layout. This firmware:

- installs into the normal application slot (below 0x200000) through the regular update mechanism;
- never formats or erases the stock data area (0x200000–0x3FA000), where the stock firmware keeps its pictures;
- uses only 4 sectors at its very end, 0x3F6000–0x3F9FFF. They store the Wi-Fi network and the settings (token,
  timezone, birthday) as A/B copies with CRC. Before writing, it checks that these sectors are empty or already
  its own. If anything else is found there, nothing is written and the clock runs without saving (the Ultra build
  erases these sectors instead, see above).
- never touches the bootloader, EEPROM (0x3FA000) or the Wi-Fi SDK sectors.

There is also a crash-loop guard: after 3 crashes in a row the clock starts in a safe mode with flash writes
off. Its update page (`/update`) stays available, so you can always install another firmware over the network.
