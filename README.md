<div align="center">

**English** · [Português](README.pt-BR.md) · [Español](README.es.md)

# Radar360 · PV2KSM Firmware

**Open firmware for the GeekMagic "Radar 360" round display (ESP32-S3)**
A smart desk companion: live flight radar, animated rain radar, weather, news, currency quotes, moon phase, horoscope, PC monitor, DMR dashboard, Wi-Fi tools and more — all on a 360×360 round screen, configured from a password‑protected web panel, updated over the air.

![Version](https://img.shields.io/badge/firmware-v0.25.0-2ba864)
![Platform](https://img.shields.io/badge/platform-ESP32--S3-informational)
![Display](https://img.shields.io/badge/display-GC9B71%20360%C3%97360-blue)
![Languages](https://img.shields.io/badge/UI-EN%20%7C%20PT%20%7C%20ES-success)
![License](https://img.shields.io/badge/license-MIT-green)
![OTA](https://img.shields.io/badge/updates-OTA-orange)

<img src="docs/images/clocks.gif" width="260" alt="The animated clocks: New Year, Earth, black hole, aurora, campfire, Nixie tubes, split-flap and gears"> <img src="docs/images/demo.gif" width="260" alt="Radar 360 cycling through its screens">

</div>

> ⚠️ **Hobby project, no warranty.** This firmware is **not** official GeekMagic software. Flashing it the first time requires **soldering** and a **USB‑TTL (3.3 V) adapter**, and you do it **at your own risk** — see [Flashing guide](docs/HARDWARE.md). The authors are not responsible for bricked devices.

---

## Highlights (what you get beyond the stock firmware)

- **Live flight radar (ADS‑B)** — planes around you on a real map, with callsign, model and altitude. Hold the button to open a plane's details, with its **route (origin → destination)**, or show it right on the map (`ORD>IND`). Center it on your city or any airport by ICAO code. Adjustable radius, plane size and color.
- **Animated rain radar** — RainViewer frames over a real basemap, with the temperature and a "rain in 15 min" style alert.
- **Weather** — now, next hours and next days (Open‑Meteo), over a photo that matches the current weather, or in the classic styles. **°C or °F**, and wind in km/h, mph, m/s or knots.
- **News** — Google News by topic, or your own RSS/Atom feed; QR code to open a story on your phone; auto "breaking" banner.
- **Currency & crypto quotes** — up to 10 pairs (AwesomeAPI), with a 15-day chart, rotating or as a list.
- **Moon** — a real photo of the Moon lit in today's phase, % illuminated, rise/set and the next phases.
- **Horoscope** — a daily reading per sign with a real "Moon in …" calculation (just for fun).
- **PC monitor** — CPU/GPU/RAM/network from LibreHardwareMonitor, as needle gauges, live charts and more.
- **DMR dashboard** — reads the "Last Heard" table from a Pi‑Star / WPSD hotspot on your LAN.
- **Wi‑Fi tools** — network scanner and a 2.4 GHz spectrum built from the scan, with the freest channel; **network devices** (ARP scan: IP, name and vendor) on the device.
- **Photo frame** — upload photos from the web panel (cropped to 360 in the browser).
- **Animated clocks** — New Year fireworks over a city, a spinning Earth, a black hole, an aurora, a campfire, Nixie tubes, an airport split-flap board and an open gear watch. Plus the photographic sky that follows your weather, the chronograph, the Christmas village and the classic faces.
- **10 ways to show the time, in any color** — thin, bold, digital, stacked, written in words, hands, ring…
- **Holiday clocks come in by themselves** — Christmas, and New Year with a real countdown and a fireworks show at midnight; then your own clock returns.
- **Three languages** — the whole interface (device **and** web panel) in **English, Português and Español**, switchable in the panel.
- **Screens by time of day** — a routine decides which screens appear in the morning, at work or at night.
- **Password‑protected web panel + OTA** — its own sign‑in page, a live image of the device, search in the settings; configure everything from a browser; update firmware over the air after the first flash. A separate **recovery mode** can always re‑flash over the browser.

## Clocks

| New Year | Earth | Black hole | Aurora |
|:--:|:--:|:--:|:--:|
| ![](docs/images/clock_new_year.png) | ![](docs/images/clock_earth.png) | ![](docs/images/clock_black_hole.png) | ![](docs/images/clock_aurora.png) |
| **Campfire** | **Nixie tubes** | **Split-flap** | **Gears** |
| ![](docs/images/clock_campfire.png) | ![](docs/images/clock_nixie.png) | ![](docs/images/clock_split_flap.png) | ![](docs/images/clock_gears.png) |

The split-flap board shows real data: the nearest flight, temperature, rain, wind and humidity.

**Time styles** (Sky, Christmas, New Year, Earth, Black hole, Aurora and Campfire): Thin, Bold, Two weights, Classic, Digital, Stacked, Outline, In words, Hands and Ring, in five ready colors or any other.

![The ten time styles](docs/images/time_styles.png)

## Screens

| Sky clock | Chronograph | Christmas | Flights |
|:--:|:--:|:--:|:--:|
| ![](docs/images/clock.png) | ![](docs/images/chronograph.png) | ![](docs/images/christmas.png) | ![](docs/images/flights.png) |
| **Weather now** | **Next hours** | **Next days** | **Rain radar** |
| ![](docs/images/weather.png) | ![](docs/images/hours.png) | ![](docs/images/days.png) | ![](docs/images/rain_radar.png) |
| **News** | **DMR** | **Horoscope** | **Moon** |
| ![](docs/images/news.png) | ![](docs/images/dmr.png) | ![](docs/images/horoscope.png) | ![](docs/images/moon.png) |
| **PC** | **Quotes** | **Network** | **Wi‑Fi** |
| ![](docs/images/pc.png) | ![](docs/images/quotes.png) | ![](docs/images/network.png) | ![](docs/images/wifi_channels.png) |

Rendered by the simulator in `tools/sim` with sample data.

## One button

| Action | What it does |
|---|---|
| **Press** | next screen (in flight details: next plane) |
| **Hold** | the screen's own action — a white line runs around the rim while you hold. Flights: plane details · Rain: hide the text · Weather: °C/°F · Photos: pause · News: QR code · DMR, Quotes, Wi‑Fi: list · Horoscope: next sign · Moon: next phases · PC: history · Network: devices · Clock: panel QR code |
| **Press twice** | back to the clock |
| **Hold 10 s** on Network (or on the clock) | a 6‑digit code to create a new panel password |

The display has **no touch panel**.

## Hardware

- **GeekMagic "Radar 360"** round display
- **ESP32‑S3‑N16R8** (16 MB flash, 8 MB PSRAM)
- **360×360 GC9B71** round LCD on a single‑lane SPI bus
- One button, USB‑C (power), 6‑pad UART header (P1) for the first flash

## Install

**First time: over a USB‑TTL cable (soldering required).** The USB‑C port is power‑only on this board, so the very first flash is done through the P1 pads with a 3.3 V USB‑TTL adapter. Full step‑by‑step, pinout notes and the **at‑your‑own‑risk** warning are in **[docs/HARDWARE.md](docs/HARDWARE.md)**.

**After that: over the air.** Once this firmware is running, open the web panel and go to **Update**:

1. Choose `radar360-vX.Y.Z-ota.bin` and wait for the restart.
2. If the release also has a `radar360-pack-vN.bin` (photos, dials, animations and fonts), choose it too, together or separately. Versions 0.25 and newer need **pack v4**; without it the animated clocks show only the time on a plain background.

The current setup is kept. If a bad flash ever bricks the normal firmware, the device falls back to **recovery mode** (hold the button ~5 s at power‑on) and shows an address where you can re‑flash from the browser.

## First run

1. On power‑up with no Wi‑Fi saved, the device starts a setup access point (its name shows on screen). Connect to it and open `192.168.4.1` (a QR code is shown too).
2. Add your Wi‑Fi network and set a panel password.
3. Reboot; the device joins your network. Its address (`radar.local`) shows on the **Network** screen.
4. Open the panel, pick your language, location and the screens you want.

## Web panel

![The web panel](docs/images/panel.png)

<img src="docs/images/panel_phone.png" alt="The panel on a phone: sign-in, home, screens, clock settings">

Four pages: **Home** (live image, quick controls, weather and the nearest flight), **Screens** (turn them on, drag to reorder, tap one to customize it), **Settings** (with search) and **Update**. Everything is configured from the browser: screens and their order, per‑screen styles and themes, units, location, flight radar, weather, news, quotes, PC, DMR, photos, brightness and night mode, time zone/NTP, and the **language** (English / Português / Español). The panel also exports/imports your settings and shows diagnostics.

**Every option explained: [Settings guide](docs/SETTINGS.md).**

## Build from source

The firmware is an Arduino‑ESP32 project. You need:

- **Arduino‑ESP32 core 3.3.x** (ESP32‑S3)
- Libraries: **LovyanGFX**, **ArduinoJson 7**, **AsyncTCP**, **ESPAsyncWebServer**
- Board: ESP32‑S3, 16 MB flash, QIO, with the custom partition table in `firmware/radar360/`

```bash
# regenerate the embedded web panel, then build
python3 tools/build_web.py
./build.sh            # see build.sh for the toolchain paths it expects
```

The build produces an OTA image (`build/radar360-vX.Y.Z-ota.bin`) you can upload from the panel. There is also a desktop **simulator** in `tools/sim/` that renders the screens without hardware (used to generate the screenshots above). `./sim . lint` draws every new screen in the three languages, both temperature units and extreme values, and fails if any text leaves the circle or overlaps another.

## Project layout

```
firmware/radar360/   ESP32-S3 firmware (Arduino/C++)
web/                 web panel (index.html) + /control PWA, embedded at build time
tools/build_web.py   gzips web/ into WebPage.h
tools/real/          scripts that build the photos, dials and animated clocks of the visual pack
tools/sim/           desktop simulator (renders the screens, no hardware)
docs/                settings guide, flashing guide and images
```

## Languages

The interface ships in **English (default), Português and Español**. Strings live inline as `T("en", "pt", "es")` (see `firmware/radar360/Lang.*`); the web panel translates itself from a dictionary and remembers the choice. Contributions for more languages are welcome.

## Credits

- Built for the **GeekMagic Radar 360** hardware (not affiliated with GeekMagic).
- Data: **adsb.fi / adsb.lol** (flights), **adsbdb.com** (routes), **RainViewer** (rain), **Open‑Meteo** (weather), **Google News** (news), **AwesomeAPI** (quotes), **RadioID.net** (DMR names), **OpenStreetMap / CARTO** (maps).
- Images: skies from **Poly Haven** (CC0); Moon map by **NASA's Scientific Visualization Studio**; Earth by **NASA** (Blue Marble and Earth at Night). Details in [NOTICE](NOTICE.md).
- Libraries: **LovyanGFX**, **ArduinoJson**, **AsyncTCP**, **ESPAsyncWebServer**.

## License

MIT — see [LICENSE](LICENSE). Do what you like, no warranty.
