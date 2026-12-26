[English](HARDWARE.md) · [Português](HARDWARE.pt-BR.md) · **Español**

# Guía de grabación: primera instalación por USB-TTL

> ## ⚠️ Léelo antes: es bajo tu propio riesgo
> En esta placa el **puerto USB-C solo alimenta**, así que la **primera** grabación de este firmware solo se puede hacer por los **puntos de soldadura P1**, con un **adaptador serie USB-TTL**. Eso significa:
> - Tienes que **soldar** una tira de pines (o cables) en los puntos de P1.
> - Usa un adaptador USB-TTL con **lógica de 3,3 V**. **Nunca uses lógica de 5 V**: puedes quemar el ESP32-S3.
> - La función de cada punto de P1 **no está impresa** en la placa. **Comprueba cada punto con un multímetro antes de conectar nada** (ver abajo). Conectar alimentación o TX/RX en el punto equivocado puede **dañar el aparato para siempre**.
> - **El orden de los puntos cambia según la versión y la revisión de la placa.** Las fotos de abajo son solo una referencia de una unidad: **no te fíes de ninguna foto ni tabla para tu placa.** Identifica siempre los puntos en *tu* revisión con el multímetro.
> - **Todo esto lo haces bajo tu propio riesgo.** Es un firmware de afición, no oficial; los autores **no se hacen responsables** de aparatos dañados.
>
> Después de la primera grabación, **todas las actualizaciones son sin cables**, desde el panel web. Sin más soldaduras.

---

## Qué necesitas

- Un **adaptador USB-TTL a 3,3 V** (CP2102, CH340, FT232; si tiene un puente de 3,3 V/5 V, ponlo en **3,3 V**).
- **Soldador** y cable fino o una tira de 6 pines.
- **Multímetro** (modo de continuidad, con pitido) para identificar los puntos.
- `esptool` (`pip install esptool`) en el ordenador.
- El archivo de la versión para el cable: `radar360-vX.Y.Z-cabo-0x0.bin`.

## El conector P1

Es la **columna de 6 puntos marcada `P1`**, cerca del USB-C y del módulo ESP32-S3. **El punto 1 es el cuadrado**; los demás son redondos.

![Placa del Radar 360: la columna P1 está en el borde izquierdo](images/board_header.jpg)

![Placa del Radar 360](images/board.jpg)

> ⚠️ **Las fotos muestran una placa concreta y son solo una referencia.** La posición y el orden de los puntos **cambian de una versión a otra**. Usa las imágenes para saber "cómo es P1", nunca como el pinout de tu placa. La tabla de abajo lista las señales que debes encontrar; **qué punto es cuál, solo lo confirma el multímetro en tu placa.**

La grabación por serie del ESP32-S3 usa estas señales:

| Señal | Va a | Nota |
|---|---|---|
| **GND** | GND del adaptador | tierra común; identifícala primero |
| **3V3** | 3V3 del adaptador (opcional) | también puedes alimentar por USB-C |
| **TXD** (placa → PC) | **RXD** del adaptador | salida de la placa |
| **RXD** (placa ← PC) | **TXD** del adaptador | entrada de la placa |
| **IO0 / BOOT** | GND durante el reinicio | para entrar en modo de grabación |

## Identifica cada punto con el multímetro (antes de nada)

Con la placa **sin alimentación**, en modo de continuidad:

1. **GND**: pita contra el blindaje metálico del módulo ESP32-S3 o contra un orificio de montaje.
2. **3V3**: pita contra el pin 3V3 del módulo o la salida del regulador (y no contra GND).
3. **IO0 / BOOT**: suele tener una resistencia hacia arriba; **no** debe pitar directamente en GND ni en 3V3.
4. **TXD / RXD**: las dos señales que quedan. Si no las distingues, **prueba de una forma y, si la grabación no empieza, invierte TXD y RXD**. Cambiar esas dos no daña nada.

Si dudas de algún punto, **para** y busca el esquema de tu revisión de placa. Equivocarse en los puntos de alimentación puede quemar la placa.

## Entrar en modo de grabación y grabar

1. Suelda cables en **GND, TXD y RXD** (y en **3V3**, si no vas a alimentar por USB-C).
2. Conecta al adaptador: **GND↔GND**, **TXD de la placa↔RXD del adaptador**, **RXD de la placa↔TXD del adaptador**. Comprueba otra vez que el adaptador está en **3,3 V**.
3. Alimenta la placa por **USB-C** *o* por el **3V3** del adaptador, **nunca por los dos**.
4. **Modo de grabación:** mantén **IO0/BOOT en GND**, corta la alimentación un instante (o pulsa reset/EN) y suelta IO0. El ESP32-S3 queda esperando la grabación.
5. Graba con esptool:

   ```bash
   esptool.py --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 \
     write_flash 0x0 radar360-vX.Y.Z-cabo-0x0.bin
   ```

   (En Windows el puerto es algo como `COM5`. Si falla, baja la velocidad a `115200`.)
6. Al terminar, quita la conexión IO0↔GND, apaga y enciende. La pantalla redonda debe encenderse.

## Después de la primera grabación

- Sin Wi-Fi guardado, el aparato abre una **red de configuración** (el nombre aparece en la pantalla, con código QR). Conéctate, abre `192.168.4.1`, añade tu Wi-Fi y crea una contraseña para el panel.
- A partir de ahí, actualiza **sin cables**: panel web → **Mantenimiento → Actualizar** → envía un `radar360-*-ota.bin`.
- Si una actualización sale mal, mantén el botón **~5 s al encender** para abrir el **modo de recuperación**, que muestra una dirección para grabar desde el navegador.

---

*Otra vez: identificar los puntos y grabar es bajo tu propio riesgo. Ante la duda, confirma con el multímetro y la documentación de la placa antes de conectar.*
