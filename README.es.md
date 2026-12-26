<div align="center">

[English](README.md) · [Português](README.pt-BR.md) · **Español**

# Radar360 · Firmware PV2KSM

**Firmware abierto para la pantalla redonda GeekMagic "Radar 360" (ESP32-S3)**
Un compañero de escritorio: radar de vuelos en vivo, radar de lluvia animado, clima, noticias, cotizaciones, fase de la Luna, horóscopo, monitor de PC, panel DMR y herramientas de Wi-Fi. Todo en una pantalla redonda de 360×360, configurado desde un panel web con contraseña y actualizado sin cables.

![Versión](https://img.shields.io/badge/firmware-v0.25.0-2ba864)
![Plataforma](https://img.shields.io/badge/plataforma-ESP32--S3-informational)
![Pantalla](https://img.shields.io/badge/pantalla-GC9B71%20360%C3%97360-blue)
![Idiomas](https://img.shields.io/badge/idiomas-EN%20%7C%20PT%20%7C%20ES-success)
![Licencia](https://img.shields.io/badge/licencia-MIT-green)

<img src="docs/images/clocks.gif" width="260" alt="Los relojes animados"> <img src="docs/images/demo.gif" width="260" alt="Las pantallas del Radar 360">

</div>

> ⚠️ **Proyecto de afición, sin garantía.** Este firmware **no** es oficial de GeekMagic. La primera grabación requiere **soldar** y un **adaptador USB-TTL de 3,3 V**, y se hace **bajo tu propio riesgo**. Consulta la [guía de grabación](docs/HARDWARE.es.md).

## Qué hace

- **Radar de vuelos en vivo (ADS-B)**: aviones a tu alrededor en un mapa real, con vuelo, modelo y altitud. Mantén el botón para abrir la ficha del avión, con la **ruta (origen → destino)**, o muestra la ruta en el propio mapa (`MAD>BCN`). Céntralo en tu ciudad o en cualquier aeropuerto.
- **Radar de lluvia animado**: RainViewer sobre el mapa, con la temperatura y avisos como "lluvia en 15 min".
- **Clima**: ahora, próximas horas y próximos días (Open-Meteo), sobre una foto que sigue el tiempo. **°C o °F**; viento en km/h, mph, m/s o nudos.
- **Relojes animados**: Año Nuevo con fuegos, la Tierra girando, agujero negro, aurora, hoguera, válvulas Nixie, paletas de aeropuerto y engranajes. Además, el Cielo con foto del tiempo, el cronógrafo, el pueblo de Navidad y los clásicos.
- **10 modelos de hora, en cualquier color**: fina, fuerte, digital, apilada, con palabras, agujas, anillo…
- **Los relojes de fecha entran solos**: Navidad, Año Nuevo (con cuenta atrás y fuegos a medianoche) y San Juan. Después vuelve tu reloj.
- **Noticias**: Google Noticias por tema o tu RSS/Atom, con código QR para abrir en el móvil.
- **Cotizaciones**: hasta 10 monedas o criptos, con gráfico de 15 días.
- **Luna, horóscopo, portarretratos** y **monitor de PC** (LibreHardwareMonitor).
- **Panel DMR**: lee el "Last Heard" de tu hotspot **Pi-Star o WPSD** en la red local.
- **Herramientas de Wi-Fi**: redes, espectro de 2,4 GHz, canal más libre y aparatos de tu red.
- **Tres idiomas** en el aparato y en el panel, **actualización sin cables** y **modo de recuperación**.

## Relojes

| Año Nuevo | Tierra | Agujero negro | Aurora |
|:--:|:--:|:--:|:--:|
| ![](docs/images/clock_new_year.png) | ![](docs/images/clock_earth.png) | ![](docs/images/clock_black_hole.png) | ![](docs/images/clock_aurora.png) |
| **Hoguera** | **Válvulas Nixie** | **Paletas** | **Engranajes** |
| ![](docs/images/clock_campfire.png) | ![](docs/images/clock_nixie.png) | ![](docs/images/clock_split_flap.png) | ![](docs/images/clock_gears.png) |

Las paletas muestran datos reales: el vuelo más cercano, temperatura, lluvia, viento y humedad.

![Los diez modelos de hora](docs/images/time_styles.png)

## Pantallas

| Cielo | Cronógrafo | Navidad | Vuelos |
|:--:|:--:|:--:|:--:|
| ![](docs/images/clock.png) | ![](docs/images/chronograph.png) | ![](docs/images/christmas.png) | ![](docs/images/flights.png) |
| **Tiempo ahora** | **Próximas horas** | **Próximos días** | **Radar de lluvia** |
| ![](docs/images/weather.png) | ![](docs/images/hours.png) | ![](docs/images/days.png) | ![](docs/images/rain_radar.png) |
| **Noticias** | **DMR** | **Horóscopo** | **Luna** |
| ![](docs/images/news.png) | ![](docs/images/dmr.png) | ![](docs/images/horoscope.png) | ![](docs/images/moon.png) |
| **PC** | **Cotizaciones** | **Red** | **Wi-Fi** |
| ![](docs/images/pc.png) | ![](docs/images/quotes.png) | ![](docs/images/network.png) | ![](docs/images/wifi_channels.png) |

Imágenes del simulador (`tools/sim`), con datos de ejemplo y la interfaz en inglés.

## Un solo botón

| Acción | Qué hace |
|---|---|
| **Una pulsación** | siguiente pantalla (en la ficha del vuelo: siguiente avión) |
| **Mantener** | la acción de la pantalla, con una línea blanca que recorre el borde. Vuelos: ficha del avión · Lluvia: oculta el texto · Clima: °C/°F · Fotos: pausa · Noticias: código QR · DMR, Cotizaciones y Wi-Fi: lista · Horóscopo: siguiente signo · Luna: próximas fases · PC: historial · Red: aparatos · Reloj: código QR del panel |
| **Dos pulsaciones** | vuelve al reloj |

La pantalla **no** es táctil.

## Instalar

**La primera vez: por cable USB-TTL, con soldadura.** El USB-C de esta placa solo alimenta. El paso a paso está en la [guía de grabación](docs/HARDWARE.es.md).

**Después: sin cables.** En el panel web, en **Actualizar**:

1. Elige `radar360-vX.Y.Z-ota.bin` y espera a que reinicie.
2. Si la versión trae un `radar360-pack-vN.bin` (fotos, esferas, animaciones y fuentes), elígelo también, junto o por separado. Desde la 0.25 hace falta el **paquete v4**; sin él, los relojes animados muestran solo la hora sobre un fondo liso.

La configuración se conserva. Si algo sale mal, mantén el botón ~5 s al encender para abrir el **modo de recuperación**.

## Primer uso

1. Sin Wi-Fi guardado, el aparato crea su propia red (el nombre aparece en la pantalla). Conéctate y abre `192.168.4.1`.
2. Añade tu Wi-Fi y crea una contraseña para el panel.
3. Reinicia y entra en tu red. La dirección (`radar.local`) aparece en la pantalla **Red**.
4. Abre el panel y elige idioma, ubicación y las pantallas que quieres ver.

## Panel web

![El panel web](docs/images/panel.png)

<img src="docs/images/panel_phone.png" alt="El panel en el móvil: entrada, inicio, pantallas y ajustes del reloj">

Cuatro páginas: **Inicio** (imagen en vivo, controles, tiempo y el vuelo más cercano), **Pantallas** (encender, arrastrar para cambiar el orden y personalizar), **Ajustes** (con búsqueda) y **Actualizar**. ¿Olvidaste la contraseña? Mantén el botón del aparato 10 s en la pantalla Red (o en el reloj): aparece un código para crear otra.

**Cada opción explicada: [guía de configuración](docs/SETTINGS.es.md).**

## Compilar

Las instrucciones para compilar, el simulador y la organización de las carpetas están en el [README en inglés](README.md#build-from-source).

## Créditos y licencia

Datos: adsb.fi / adsb.lol, adsbdb.com, RainViewer, Open-Meteo, Google Noticias, AwesomeAPI, RadioID.net y OpenStreetMap / CARTO. Imágenes: Poly Haven (CC0) y NASA. Detalles en [NOTICE](NOTICE.md). Sin relación con GeekMagic. Licencia [MIT](LICENSE).
