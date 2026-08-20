# Auto Watering — daisy-chained plant watering system

[Русский](README.ru.md) | **English**

A fully custom, offline plant watering system with an unusual topology:

- **One smart controller** (ESP32-C3 Super Mini) — serves a captive-portal web UI for
  configuration, schedules waterings, drives its own pump, and deep-sleeps between cycles.
- **Any number of dumb nodes** (CH32V003F4P6, a ~$0.20 RISC-V MCU) — daisy-chained over a
  one-way UART. A node has no address and no configuration: its identity is its position
  in the chain. All nodes run identical firmware.
- **Zero idle power on the nodes** — the controller physically cuts power to the whole
  chain between waterings.

```
   Controller (ESP32-C3) ──TX──▶ Node 1 ──TX──▶ Node 2 ──TX──▶ Node 3 ...
   web UI, scheduler,          CH32V003       CH32V003       CH32V003
   pump #0, chain power        + pump         + pump         + pump
```

## How it works

**Configuration.** On power-on the controller opens a Wi-Fi access point (`Watering-Setup`)
with a captive portal for 7 minutes. From a phone you manage a plant database (name,
ml per watering, interval in hours), assign a plant profile and plant count to each node,
and calibrate the pumps ("seconds per 100 ml"). A "test watering" button runs a full cycle
immediately, ignoring the schedule, so calibration can be verified with a measuring cup.
Settings are persisted to LittleFS as JSON.

**Scheduling.** There is no RTC. Each node keeps a countdown (`secondsUntilNextWatering`)
that is persisted before every deep sleep. The controller sleeps until the smallest
countdown expires, waters whatever is due, recharges those countdowns from the plant
profiles, subtracts the slept time from the rest, and goes back to sleep.

**Chain protocol.** One packet per watering cycle:

```
[count: 1 byte][duration node 1: uint16 BE][duration node 2: uint16 BE]...
```

Every node treats the *first* entry as its own: it consumes 2 bytes, decrements the count,
and forwards the remainder byte-by-byte (no buffering — RAM usage is flat regardless of
chain length). To the next node the packet looks identical, just one entry shorter.

## Repository layout

```
controller/                 ESP32-C3 firmware (PlatformIO, Arduino framework)
  src/                      modular sources: WebPortal, SettingsStore, WateringPlanBuilder,
                            DataFormatter/DataTransmiter (chain protocol), PowerManager, ...
  data/www/                 web UI (vanilla HTML/CSS/JS, served from LittleFS)
node/                       CH32V003 firmware (PlatformIO, WCH noneos-sdk, bare metal C)
  src/                      NodeReceiver (chain protocol) + Pump driver
hardware/                   EasyEDA board sources + schematics (controller and node)
cnc/                        G-code for CNC-milled PCBs (isolation milling, drill, edge cuts)
3d/                         STLs: controller case, solder-mask stencils, bottle stand
docs/                       images for this README
```

## Hardware

- Both PCBs are designed in EasyEDA and can be CNC-milled at home (G-code included)
  or ordered from any fab.
- Both boards support **5 V and 3.3 V pumps**: on the controller board the voltage is selected
  by a solder jumper (bridged once at assembly); the node board is universal, no jumper needed.
- Solder mask is applied through the 3D-printed stencils in `3d/PCB Mask`.

### Bill of materials (core)

| Part | Qty | Notes |
|---|---|---|
| ESP32-C3 Super Mini | 1 | controller |
| CH32V003F4P6 | 1 per node | TSSOP-20 |
| Vibration pump 5 V or 3.3 V | 1 per watering point | |
| WCH-LinkE | 1 | node programmer (or use minichlink) |
| MOSFETs, regulator, passives | — | see board sources |

## Building and flashing

Both projects use [PlatformIO](https://platformio.org/).

**Controller** (firmware + web UI filesystem):

```sh
cd controller
pio run -t upload      # firmware
pio run -t uploadfs    # web UI → LittleFS
```

Debug logging goes over the native USB CDC and is controlled by the
`WATERING_DEBUG_LOG` flag in `platformio.ini`; remove the flag and every log line
compiles out of the release build.

**Node** (via WCH-LinkE, or use the `minichlink` environment):

```sh
cd node
pio run -e ch32v003f4p6_evt_r0 -t upload
```

## First run

1. Wire the chain: controller TX → node 1 RX, node 1 TX → node 2 RX, ...; common
   power bus for the chain switched by the controller.
2. Power up. Join the `Watering-Setup` Wi-Fi network from a phone (password in
   `src/config/config.h`); the config page opens as a captive portal.
3. Add plants to the database, add nodes, assign plants to nodes.
4. Calibrate: run "Test watering" with a measuring cup and adjust "seconds per 100 ml".
5. Done — after the 7-minute window the controller waters whatever is due and goes
   to sleep. To reconfigure later, power-cycle it.

## Limitations / roadmap

- The UART link is one-way: no delivery ack from the nodes yet. Planned: loop the chain
  tail back into the controller RX to close the ring.
- No checksum on the chain packet (a CRC byte is a cheap planned addition).
- No time-of-day scheduling ("every 72 h" works, "at 7 am" doesn't — there is no clock).
  Planned: optional home Wi-Fi credentials in the portal + a brief NTP sync on each wake,
  falling back to countdown mode when offline; or a DS3231 RTC module as an offline alternative.
- Watering is open-loop (time-based); soil moisture sensing is a possible extension.

## License

MIT — see [LICENSE](LICENSE).
