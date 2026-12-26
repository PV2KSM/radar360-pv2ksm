[English](HARDWARE.md) · **Português** · [Español](HARDWARE.es.md)

# Guia de gravação: primeira instalação por USB-TTL

> ## ⚠️ Leia antes: é por sua conta e risco
> Nesta placa a **porta USB-C só alimenta**, então a **primeira** gravação deste firmware só pode ser feita pelos **pontos de solda P1**, com um **adaptador serial USB-TTL**. Isso significa:
> - Você precisa **soldar** uma barra de pinos (ou fios) nos pontos do P1.
> - Use um adaptador USB-TTL com **lógica de 3,3 V**. **Nunca use lógica de 5 V**: pode queimar o ESP32-S3.
> - A função de cada ponto do P1 **não está escrita** na placa. **Confira cada ponto com um multímetro antes de ligar qualquer coisa** (veja abaixo). Ligar alimentação ou TX/RX no ponto errado pode **estragar o aparelho de vez**.
> - **A ordem dos pontos muda conforme a versão e a revisão da placa.** As fotos abaixo são só referência de uma unidade: **não confie em nenhuma foto ou tabela para a sua placa.** Sempre identifique os pontos na *sua* revisão com o multímetro.
> - **Você faz tudo isto por sua conta e risco.** Este é um firmware de hobby, não oficial; os autores **não se responsabilizam** por aparelhos danificados.
>
> Depois da primeira gravação, **todas as atualizações são sem fio**, pelo painel web. Sem mais solda.

---

## O que você precisa

- Um **adaptador USB-TTL em 3,3 V** (CP2102, CH340, FT232; se tiver jumper de 3,3 V/5 V, deixe em **3,3 V**).
- **Ferro de solda** e fio fino ou uma barra de 6 pinos.
- **Multímetro** (modo de continuidade, com bipe) para identificar os pontos.
- `esptool` (`pip install esptool`) no computador.
- O arquivo da versão para o cabo: `radar360-vX.Y.Z-cabo-0x0.bin`.

## O conector P1

É a **coluna de 6 pontos marcada `P1`**, perto do USB-C e do módulo ESP32-S3. **O ponto 1 é o quadrado**; os outros são redondos.

![Placa do Radar 360: a coluna P1 fica na borda esquerda](images/board_header.jpg)

![Placa do Radar 360](images/board.jpg)

> ⚠️ **As fotos mostram uma placa específica e são só referência.** A posição e a ordem dos pontos **mudam de versão para versão**. Use as imagens para saber "como é o P1", nunca como pinagem da sua placa. A tabela abaixo lista os sinais que você precisa achar; **qual ponto é qual, só o multímetro na sua placa confirma.**

A gravação pela serial do ESP32-S3 usa estes sinais:

| Sinal | Vai em | Observação |
|---|---|---|
| **GND** | GND do adaptador | terra comum; identifique primeiro |
| **3V3** | 3V3 do adaptador (opcional) | também dá para alimentar pelo USB-C |
| **TXD** (placa → PC) | **RXD** do adaptador | saída da placa |
| **RXD** (placa ← PC) | **TXD** do adaptador | entrada da placa |
| **IO0 / BOOT** | GND durante o reinício | para entrar no modo de gravação |

## Identifique cada ponto com o multímetro (antes de tudo)

Com a placa **desligada**, no modo de continuidade:

1. **GND**: apita contra a blindagem de metal do módulo ESP32-S3 ou contra um furo de fixação.
2. **3V3**: apita contra o pino 3V3 do módulo ou a saída do regulador (e não contra o GND).
3. **IO0 / BOOT**: costuma ter um resistor para cima; **não** deve apitar direto em GND nem em 3V3.
4. **TXD / RXD**: os dois sinais que sobram. Se não der para diferenciar, **tente de um jeito e, se a gravação não começar, inverta TXD e RXD**. Trocar esses dois não estraga nada.

Se tiver dúvida em qualquer ponto, **pare** e procure o esquema da sua revisão de placa. Errar nos pontos de alimentação pode queimar a placa.

## Entrar no modo de gravação e gravar

1. Solde fios em **GND, TXD e RXD** (e em **3V3**, se não for alimentar pelo USB-C).
2. Ligue ao adaptador: **GND↔GND**, **TXD da placa↔RXD do adaptador**, **RXD da placa↔TXD do adaptador**. Confira de novo se o adaptador está em **3,3 V**.
3. Alimente a placa pelo **USB-C** *ou* pelo **3V3** do adaptador, **nunca pelos dois**.
4. **Modo de gravação:** mantenha **IO0/BOOT em GND**, corte a energia por um instante (ou pulse o reset/EN) e solte o IO0. O ESP32-S3 fica esperando a gravação.
5. Grave com o esptool:

   ```bash
   esptool.py --chip esp32s3 --port /dev/ttyUSB0 --baud 460800 \
     write_flash 0x0 radar360-vX.Y.Z-cabo-0x0.bin
   ```

   (No Windows a porta é algo como `COM5`. Se falhar, baixe a velocidade para `115200`.)
6. No fim, tire a ligação IO0↔GND, desligue e ligue de novo. A tela redonda deve acender.

## Depois da primeira gravação

- Sem Wi-Fi salvo, o aparelho abre uma **rede de configuração** (o nome aparece na tela, com QR code). Conecte, abra `192.168.4.1`, adicione o seu Wi-Fi e crie uma senha para o painel.
- Daí em diante, atualize **sem fio**: painel web → **Manutenção → Atualizar** → envie um `radar360-*-ota.bin`.
- Se uma atualização der errado, segure o botão por **~5 s ao ligar** para abrir o **modo de recuperação**, que mostra um endereço para gravar pelo navegador.

---

*De novo: identificar os pontos e gravar é por sua conta e risco. Na dúvida, confirme com o multímetro e a documentação da placa antes de ligar.*
