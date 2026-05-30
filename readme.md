# ESP32 USB-to-TTL serial bridge

Turn a cheap ESP32 dev board (WROOM/WROVER/etc.) into a USB-to-TTL serial
adapter, like a CP2102 or FT232 dongle. The on-board USB-UART chip handles
the PC side; the ESP32 just shuffles bytes between UART0 and UART2.

```
PC <--USB--> [USB-UART on board] <--UART0--> ESP32 <--UART2--> Target
```

Useful when you need to:
- Talk to a board's debug UART (u-boot, Linux console, MCU bootloaders, etc.).
- Bridge to something running at an odd baud (1500000, 921600, ...).
- Avoid digging through a drawer for the "real" USB-TTL dongle.

## Wiring

| ESP32 pin    | Target           |
|--------------|------------------|
| GPIO17 (TX2) | Target RX        |
| GPIO16 (RX2) | Target TX        |
| GND          | Target GND       |
| 3V3 (opt.)   | Target VCC (3V3) |

> ESP32 GPIOs are **3.3V only**. Use a level shifter for 5V targets.

## Configure

Edit `src/main.cpp`:

- `PC_BAUD`     - baud between PC and ESP32 (default `115200`).
- `TARGET_BAUD` - baud between ESP32 and target.
- `TTL_TX_PIN` / `TTL_RX_PIN` - swap if you want different GPIOs.

## Build, flash, monitor

```bash
pio run -t upload
pio device monitor -b 115200
```

Or just:

```bash
./autorun.sh
```

Anything you type in the monitor goes out GPIO17. Anything the target sends
on GPIO16 shows up in the monitor.

## Helper scripts

- `autorun.sh`     - build, flash, open monitor.
- `monitor.sh`     - open the serial monitor only.
- `clean.sh`       - `pio run -t clean`.
- `fullclean.sh`   - nukes `.pio/` for a fresh build.
- `decode_crash.sh` - pipe a crash backtrace into it to resolve addresses.

## Why

My USB-TTL adapter gave up partway through a project, and the only spare
board within arm's reach was an ESP32 dev kit. Turns out it makes a pretty
decent stand-in — the on-board USB-UART chip does the hard part, and the
ESP32 just relays bytes between its two UARTs. Cleaned it up and tossed it
on GitHub in case anyone else ends up rummaging for a serial adapter at 2am.

## License

MIT — see [`LICENSE`](./LICENSE).
