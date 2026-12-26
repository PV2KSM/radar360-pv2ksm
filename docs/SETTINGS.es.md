[English](SETTINGS.md) · [Português](SETTINGS.pt-BR.md) · **Español**

# Guía de configuración

Todo se hace en el panel web: abre `http://radar.local` (o la dirección de la pantalla Red). Todo se aplica al instante; solo el Wi-Fi y el nombre en la red tienen botón de guardar, porque reinician el aparato. ¿Buscas algo? Escríbelo en la búsqueda de **Ajustes**.

![panel](images/panel.png)

## Reloj

Mantén el botón en el reloj para mostrar el código QR del panel.

| Opción | Qué hace |
|---|---|
| **Estilo** | **Animados:** Tierra, Agujero negro, Aurora, Hoguera, Válvulas Nixie, Paletas, Engranajes. **Foto y fechas:** Cielo, Año Nuevo, Cronógrafo, Navidad. **Clásicos:** Clásico, Anillo 24 h, Minimal, Reloj de bolsillo, Simple. **Panel de avión:** Cockpit, Altímetro, Horizonte artificial, Brújula HSI. |
| **Modelo de la hora** | Fina, Fuerte, Dos pesos, Clásica, Digital, Apilada, Contorno, Con palabras, Agujas o Anillo. Vale para Cielo, Navidad, Año Nuevo, Tierra, Agujero negro, Aurora y Hoguera; los demás tienen su propia forma de mostrar la hora. |
| **Color de la hora** | Cinco colores listos, o cualquier otro en la rueda de colores. |
| **Tierra** | *Girando*: una vuelta cada 4 minutos, acelerada. *Fija sobre tu ciudad*: el día y la noche como están ahora. |
| **Cambiar solo en las fechas** | Navidad del 18 al 26/12, Año Nuevo del 27/12 al 1/1 y San Juan del 12 al 29/6 (solo en portugués y español). Elegir otro reloj durante una fecha descarta esa fecha; la siguiente entra con normalidad. |
| **Ver la llegada del Año Nuevo** | Muestra ahora los 10 segundos finales y los fuegos, unos 35 s. El 31/12, si el reloj de Año Nuevo es el activo, el aparato vuelve solo a él poco antes de medianoche. |

## Vuelos

Mantén el botón para la ficha del avión destacado, con la ruta (origen → destino). Una pulsación pasa al siguiente; dos pulsaciones salen.

| Opción | Qué hace |
|---|---|
| **Aspecto** | Panel de vuelo (brújula en el borde) o el sonar original con barrido. |
| **Radio** | De 5 a 250 km alrededor del centro. |
| **Actualizar cada** | De 5 a 120 s. |
| **Altitud mínima y máxima, máximo de aviones, tipos, aviones en tierra** | Lo que aparece en el radar. |
| **Fuente de datos** | adsb.fi, adsb.lol o ambas (recomendado). |
| **Mapa** | Oscuro, claro, automático (claro de día) o sin mapa. |
| **Distancia, altitud, velocidad** | nm/km/mi, pies/m, nudos/km/h/mph. |
| **Centro del radar** | Tu ubicación o un aeropuerto por su código ICAO (ej.: LEMD). |
| **Número de vuelo, altitud, modelo, estela, anillos** | Lo que aparece junto a cada avión. |
| **Origen y destino** | Escribe la ruta (`MAD>BCN`) junto a los vuelos de aerolíneas. Viene apagado. El aparato consulta un vuelo a la vez en adsbdb.com, así que las rutas van apareciendo en unos segundos. |
| **Icono, color, tamaño** | Silueta del tipo o flecha; blanco, por altitud, por categoría o un solo color; cuatro tamaños. |

## Radar de lluvia y clima

Mantén el botón para ocultar el texto (radar de lluvia) o cambiar °C y °F (clima).

| Opción | Qué hace |
|---|---|
| **Alcance** | Región, estado, país o continente. |
| **Cuadros de la animación, velocidad** | Cuánto tiempo de lluvia aparece y a qué ritmo. |
| **Mapa** | Oscuro, claro, automático o ninguno. |
| **Temperatura sobre el radar** | Nueve aspectos, del texto limpio al termómetro y LCD retro. |
| **Aspecto (ahora, horas, días)** | Foto del tiempo actual o los dibujos originales. |
| **Ubicación del clima** | Usar una ciudad distinta a la del radar de vuelos. |

## Noticias, cotizaciones, DMR, PC y lo demás

| Opción | Qué hace |
|---|---|
| **Noticias** | Temas de Google Noticias, una búsqueda o tu RSS/Atom. Tiempo por titular, actualización, siete aspectos y última hora automática. Mantén para el código QR de la noticia. |
| **Cotizaciones** | Moneda local, hasta 10 monedas o criptos, tres aspectos. Mantén para la lista completa. |
| **ID DMR** | Dirección de un hotspot **Pi-Star o WPSD** en tu red (ej.: `pi-star.local`, `wpsd.local` o la IP). Nombre y ciudad vienen de RadioID.net. Siete aspectos. Mantén para la lista. |
| **PC** | Dirección de un PC con Windows y LibreHardwareMonitor, con *Remote Web Server* activo (puerto 8085, sin contraseña). |
| **Marco de fotos** | Las fotos se recortan en el navegador. Tiempo por foto, orden aleatorio, transición, reloj sobre la foto y avisos del clima. |
| **Horóscopo, Luna, Red, Wi-Fi** | Signos y tema; foto de la Luna o anillo del ciclo; aspecto de instrumento o simple. |

## Página Ajustes

| Opción | Qué hace |
|---|---|
| **Unidades** | °C o °F, y viento en km/h, mph, m/s o nudos, en todas las pantallas. |
| **Idioma y hora** | English, Português o Español; zona horaria (o cualquier zona POSIX), servidores NTP y segundos en el reloj. |
| **Pantalla y brillo** | Brillo de día y de noche con horario, rotación y cambio automático de pantalla. |
| **Rutina** | Hasta 4 horarios, cada uno con sus pantallas: por ejemplo tiempo y vuelos por la mañana, solo el reloj por la noche. Fuera de los horarios aparecen todas las pantallas encendidas. Si dos horarios se cruzan, vale el primero. |
| **Ubicación** | Búsqueda por ciudad o un toque en el mapa. La usan vuelos, clima y Luna. |
| **Wi-Fi** | Varias redes; el aparato entra en la más fuerte. |
| **Mapas** | CARTO (requiere una clave gratis) u OpenStreetMap (sin clave). |
| **Contraseña y acceso** | Usuario y contraseña del panel, cerrar todas las sesiones y el nombre en la red (`radar.local`). **Cambia la contraseña de fábrica.** |
| **Copia de seguridad** | Guarda la configuración en un archivo. **Contiene las contraseñas del Wi-Fi y del panel: nunca lo publiques en una issue.** |
| **Apariencia del panel** | Oscuro o claro, color, esquinas, tamaño del texto e imagen en vivo, solo en ese navegador. |
| **Rendimiento** | Velocidad del procesador, pantalla turbo (con prueba de 20 s) y tiempo de dibujo por pantalla. |
| **Diagnóstico** | Memoria, red y el motivo de los últimos reinicios. |
| **Reiniciar y restaurar** | Reiniciar, modo de recuperación y valores de fábrica. La recuperación también se abre manteniendo el botón ~5 s al encender. |

## Entrar en el panel

El primer acceso es `admin` / `radar360`. *Mantener la sesión* dura un año en ese navegador; sin eso, sales al cerrarlo. La contraseña no se envía al entrar, pero el panel es HTTP simple: úsalo en tu red y no lo abras a internet. Los programas pueden seguir usando HTTP Digest.

**¿Olvidaste la contraseña?** Abre la pantalla Red en el aparato y mantén el botón 10 segundos (sin la pantalla Red, hazlo en el reloj). Aparece un código de 6 números, válido 5 minutos. En la página de entrada, toca *Olvidé la contraseña* y escribe el código con la contraseña nueva.

## Página Actualizar

Elige `radar360-vX.Y.Z-ota.bin` y, cuando la versión lo pida, `radar360-pack-vN.bin`, juntos o por separado. El panel reconoce cada uno y los envía en el orden correcto.

Volver al [README](../README.es.md).
