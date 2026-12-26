**English** · [Português](SETTINGS.pt-BR.md) · [Español](SETTINGS.es.md)

# Settings guide

Everything is set in the web panel: open `http://radar.local` (or the address on the Network screen). Changes under **Screens** apply at once.

![panel](images/panel.png)

## Clock

Hold the button on the clock to show the panel's QR code.

| Option | What it does |
|---|---|
| **Style** | **Animated:** Earth, Black hole, Aurora, Campfire, Nixie tubes, Split-flap, Gears. **Photo and holidays:** Sky, New Year, Chronograph, Christmas. **Classics:** Classic, 24 h ring, Minimal, Pocket watch, Simple. **Aircraft panel:** Cockpit, Altimeter, Artificial horizon, HSI compass. |
| **Time style** | Thin, Bold, Two weights, Classic, Digital, Stacked, Outline, In words, Hands or Ring. Works with Sky, Christmas, New Year, Earth, Black hole, Aurora and Campfire; the other clocks have their own way to show the time. |
| **Time color** | Five ready colors, or any color in the last box. |
| **Earth** | *Spinning*: a turn every 4 minutes, sped up for looks. *Still over your city*: day and night as they are right now. |
| **Switch by itself on holidays** | Christmas from Dec 18 to 26, New Year from Dec 27 to Jan 1, and the June bonfire from Jun 12 to 29 (Portuguese and Spanish only). Picking another clock during a holiday turns that holiday off; the next one still comes in. |
| **Preview the New Year countdown** | Shows the last 10 seconds and the fireworks now, for about 35 s. On Dec 31 the device goes to the clock by itself just before midnight, if the New Year clock is the active one. |

## Flights

Hold the button for the details of the highlighted plane, with its route (origin → destination). Press for the next plane, press twice to leave.

| Option | What it does |
|---|---|
| **Look** | Flight panel (compass on the rim) or the original sonar with a sweep. |
| **Radius** | 5 to 250 km around the center. |
| **Refresh every** | 5 to 120 s. |
| **Min / max altitude, max planes, types, planes on the ground** | What shows up on the radar. |
| **Data source** | adsb.fi, adsb.lol or both (recommended). |
| **Map** | Dark, light, automatic (light by day) or no map. |
| **Distance, altitude, speed** | nm/km/mi, ft/m, kt/km/h/mph. |
| **Radar center** | Your location, or an airport by ICAO code (e.g. KORD). |
| **Callsign, altitude, model, trail, rings** | What is written next to each plane. |
| **Icon, color, size** | Type silhouette or arrow; white, by altitude, by category or a single color; four sizes. |

## Rain radar and weather

Hold the button to hide the text (rain radar) or to switch °C and °F (weather).

| Option | What it does |
|---|---|
| **Range** | Region, state, country or continent. |
| **Animation frames, speed** | How far back the rain goes and how fast it plays. |
| **Map** | Dark, light, automatic or none. |
| **Temperature over the radar** | Nine looks, from clean text to thermometer and retro LCD. |
| **Look (now, hours, days)** | Photo of the current weather or the original drawings. |
| **Weather location** | Use a city different from the flight radar. |

## News, quotes, DMR, PC and the rest

| Option | What it does |
|---|---|
| **News** | Google News topics, a search, or your own RSS/Atom feed. Time per headline, refresh, seven looks and automatic breaking banner. Hold for the story's QR code. |
| **Quotes** | Local currency, up to 10 currencies or cryptos, three looks. Hold for the full list. |
| **DMR ID** | Address of a **Pi-Star or WPSD** hotspot on your network (e.g. `pi-star.local`, `wpsd.local` or its IP). Name and city come from RadioID.net. Seven looks. Hold for the list. |
| **PC** | Address of a Windows PC running LibreHardwareMonitor with *Remote Web Server* on (port 8085, no password). |
| **Photo frame** | Photos are cropped in the browser. Time per photo, random order, fade, clock over the photo and weather alerts. |
| **Horoscope, Moon, Network, Wi-Fi** | Signs and theme; Moon photo or cycle ring; instrument or simple look. |

## Device tab

| Option | What it does |
|---|---|
| **Units** | °C or °F, and wind in km/h, mph, m/s or knots, for every screen. |
| **Language and time** | English, Português or Español; time zone (or any POSIX zone), NTP servers and seconds on the clock. |
| **Screen** | Day and night brightness with a schedule, rotation, automatic screen change, processor speed and turbo screen bus (with a 20 s test). |
| **Location** | City search or a tap on the map. Used by flights, weather and the Moon. |
| **Wi-Fi** | Several networks; the device joins the strongest one. |
| **Maps** | CARTO (needs a free key) or OpenStreetMap (no key). |
| **Access** | Network name (`radar.local`), panel user and password. **Change the default password.** |
| **Panel appearance** | Dark or light, accent color, corners and text size, only in that browser. |

## Maintenance tab

| Option | What it does |
|---|---|
| **Update** | Send `radar360-vX.Y.Z-ota.bin`. |
| **Visual pack** | Send `radar360-pack-vN.bin` when a version asks for it. |
| **Restart, recovery mode, factory reset** | Recovery also opens by holding the button for ~5 s at power-on. |
| **Backup** | Saves your settings to a file. **It contains your Wi-Fi and panel passwords: never post it in an issue.** |
| **Performance, diagnostics** | Draw time per screen and the reason of the last restarts. |

Back to the [README](../README.md).
