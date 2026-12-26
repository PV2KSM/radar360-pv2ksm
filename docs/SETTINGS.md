**English** · [Português](SETTINGS.pt-BR.md) · [Español](SETTINGS.es.md)

# Settings guide

Everything is set in the web panel: open `http://radar.local` (or the address on the Network screen). Changes apply at once; only Wi-Fi and the network name have a save button, because they restart the device. Looking for something? Type it in the search box under **Settings**.

![panel](images/panel.png)

## Clock

Hold the button on the clock to show the panel's QR code.

| Option | What it does |
|---|---|
| **Style** | **Animated:** Earth, Black hole, Aurora, Campfire, Nixie tubes, Split-flap, Gears. **Photo and holidays:** Sky, New Year, Chronograph, Christmas. **Classics:** Classic, 24 h ring, Minimal, Pocket watch, Simple. **Aircraft panel:** Cockpit, Altimeter, Artificial horizon, HSI compass. |
| **Time style** | Thin, Bold, Two weights, Classic, Digital, Stacked, Outline, In words, Hands or Ring. Works with Sky, Christmas, New Year, Earth, Black hole, Aurora and Campfire; the other clocks have their own way to show the time. |
| **Time color** | Five ready colors, or any color in the color wheel. |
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
| **Flight number, altitude, model, trail, rings** | What is written next to each plane. |
| **Origin and destination** | Writes the route (`ORD>IND`) next to airline flights. Off by default. The device looks up one flight at a time at adsbdb.com, so the routes fill in over a few seconds. |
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

## Settings page

| Option | What it does |
|---|---|
| **Units** | °C or °F, and wind in km/h, mph, m/s or knots, for every screen. |
| **Language and time** | English, Português or Español; time zone (or any POSIX zone), NTP servers and seconds on the clock. |
| **Screen and brightness** | Day and night brightness with a schedule, rotation and automatic screen change. |
| **Routine** | Up to 4 periods, each with its own screens: for example weather and flights in the morning, only the clock at night. Outside the periods every enabled screen appears. If two periods overlap, the first one wins. |
| **Location** | City search or a tap on the map. Used by flights, weather and the Moon. |
| **Wi-Fi** | Several networks; the device joins the strongest one. |
| **Maps** | CARTO (needs a free key) or OpenStreetMap (no key). |
| **Password and access** | Panel user and password, sign out everywhere, and the network name (`radar.local`). **Change the default password.** |
| **Backup** | Saves your settings to a file. **It contains your Wi-Fi and panel passwords: never post it in an issue.** |
| **Panel appearance** | Dark or light, accent color, corners, text size and live image, only in that browser. |
| **Performance** | Processor speed, turbo screen bus (with a 20 s test) and draw time per screen. |
| **Diagnostics** | Memory, network and the reason of the last restarts. |
| **Restart and restore** | Restart, recovery mode and factory reset. Recovery also opens by holding the button for ~5 s at power-on. |

## Signing in

The first access is `admin` / `radar360`. *Keep me signed in* lasts a year in that browser; without it, you leave when the browser closes. The password itself is not sent when you sign in, but the panel is plain HTTP: use it on your own network and do not open it to the internet. Programs can still use HTTP Digest.

**Forgot the password?** Open the Network screen on the device and hold the button for 10 seconds (without the Network screen, do it on the clock). A 6-digit code appears and is good for 5 minutes. On the sign-in page, tap *Forgot my password* and type it with the new password.

## Update page

Choose `radar360-vX.Y.Z-ota.bin` and, when a version asks for it, `radar360-pack-vN.bin`, together or separately. The panel tells them apart and sends them in the right order.

Back to the [README](../README.md).
