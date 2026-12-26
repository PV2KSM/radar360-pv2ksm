<div align="center">

[English](README.md) · **Português** · [Español](README.es.md)

# Radar360 · Firmware PV2KSM

**Firmware aberto para a tela redonda GeekMagic "Radar 360" (ESP32-S3)**
Um companheiro de mesa: radar de voos ao vivo, radar de chuva animado, clima, notícias, cotações, fase da Lua, horóscopo, monitor de PC, painel DMR e ferramentas de Wi-Fi. Tudo numa tela redonda de 360×360, configurado por um painel web com senha e atualizado sem fio.

![Versão](https://img.shields.io/badge/firmware-v0.25.0-2ba864)
![Plataforma](https://img.shields.io/badge/plataforma-ESP32--S3-informational)
![Tela](https://img.shields.io/badge/tela-GC9B71%20360%C3%97360-blue)
![Idiomas](https://img.shields.io/badge/idiomas-EN%20%7C%20PT%20%7C%20ES-success)
![Licença](https://img.shields.io/badge/licen%C3%A7a-MIT-green)

<img src="docs/images/clocks.gif" width="260" alt="Os relógios animados"> <img src="docs/images/demo.gif" width="260" alt="As telas do Radar 360">

</div>

> ⚠️ **Projeto de hobby, sem garantia.** Este firmware **não** é oficial da GeekMagic. A primeira gravação exige **solda** e um **adaptador USB-TTL de 3,3 V**, e é feita **por sua conta e risco**. Veja o [guia de gravação](docs/HARDWARE.pt-BR.md).

## O que ele faz

- **Radar de voos ao vivo (ADS-B)**: aviões em volta de você num mapa de verdade, com voo, modelo e altitude. Segure o botão para abrir a ficha do avião, com a **rota (origem → destino)**, ou mostre a rota direto no mapa (`GRU>CNF`). Centralize na sua cidade ou em qualquer aeroporto.
- **Radar de chuva animado**: RainViewer sobre o mapa, com a temperatura e avisos como "chuva em 15 min".
- **Clima**: agora, próximas horas e próximos dias (Open-Meteo), sobre uma foto que acompanha o tempo. **°C ou °F**; vento em km/h, mph, m/s ou nós.
- **Relógios animados**: Ano Novo com fogos, Terra girando, buraco negro, aurora, fogueira, válvulas Nixie, palhetas de aeroporto e engrenagens. E também o Céu com foto do tempo, o cronógrafo, a vila de Natal e os clássicos.
- **10 modelos de hora, em qualquer cor**: fina, forte, digital, empilhada, por extenso, ponteiros, anel…
- **Relógios de data entram sozinhos**: Natal, Ano Novo (com contagem e fogos à meia-noite) e festa junina. Depois o seu relógio volta.
- **Notícias**: Google Notícias por assunto ou o seu RSS/Atom, com QR code para abrir no celular.
- **Cotações**: até 10 moedas ou criptos, com gráfico de 15 dias.
- **Lua, horóscopo, porta-retrato** e **monitor de PC** (LibreHardwareMonitor).
- **Painel DMR**: lê o "Last Heard" do seu hotspot **Pi-Star ou WPSD** na rede local.
- **Ferramentas de Wi-Fi**: redes, espectro de 2,4 GHz, canal mais livre e aparelhos da sua rede.
- **Três idiomas** no aparelho e no painel, **atualização sem fio** e **modo de recuperação**.

## Relógios

| Ano Novo | Terra | Buraco negro | Aurora |
|:--:|:--:|:--:|:--:|
| ![](docs/images/clock_new_year.png) | ![](docs/images/clock_earth.png) | ![](docs/images/clock_black_hole.png) | ![](docs/images/clock_aurora.png) |
| **Fogueira** | **Válvulas Nixie** | **Palhetas** | **Engrenagens** |
| ![](docs/images/clock_campfire.png) | ![](docs/images/clock_nixie.png) | ![](docs/images/clock_split_flap.png) | ![](docs/images/clock_gears.png) |

As palhetas mostram dados de verdade: o voo mais perto, temperatura, chuva, vento e umidade.

![Os dez modelos de hora](docs/images/time_styles.png)

## Telas

| Céu | Cronógrafo | Natal | Voos |
|:--:|:--:|:--:|:--:|
| ![](docs/images/clock.png) | ![](docs/images/chronograph.png) | ![](docs/images/christmas.png) | ![](docs/images/flights.png) |
| **Tempo agora** | **Próximas horas** | **Próximos dias** | **Radar de chuva** |
| ![](docs/images/weather.png) | ![](docs/images/hours.png) | ![](docs/images/days.png) | ![](docs/images/rain_radar.png) |
| **Notícias** | **DMR** | **Horóscopo** | **Lua** |
| ![](docs/images/news.png) | ![](docs/images/dmr.png) | ![](docs/images/horoscope.png) | ![](docs/images/moon.png) |
| **PC** | **Cotações** | **Rede** | **Wi-Fi** |
| ![](docs/images/pc.png) | ![](docs/images/quotes.png) | ![](docs/images/network.png) | ![](docs/images/wifi_channels.png) |

Imagens do simulador (`tools/sim`), com dados de exemplo e a interface em inglês.

## Um botão só

| Ação | O que faz |
|---|---|
| **Um toque** | próxima tela (na ficha do voo: próximo avião) |
| **Segurar** | a ação da tela, com uma linha branca correndo pela borda. Voos: ficha do avião · Chuva: esconde o texto · Clima: °C/°F · Fotos: pausa · Notícias: QR code · DMR, Cotações e Wi-Fi: lista · Horóscopo: próximo signo · Lua: próximas fases · PC: histórico · Rede: aparelhos · Relógio: QR code do painel |
| **Dois toques** | volta ao relógio |

A tela **não** é sensível ao toque.

## Instalar

**Primeira vez: pelo cabo USB-TTL, com solda.** O USB-C desta placa só alimenta. O passo a passo está no [guia de gravação](docs/HARDWARE.pt-BR.md).

**Depois: sem fio.** No painel web, em **Atualizar**:

1. Escolha `radar360-vX.Y.Z-ota.bin` e espere reiniciar.
2. Se a versão trouxer um `radar360-pack-vN.bin` (fotos, mostradores, animações e fontes), escolha também, junto ou separado. Da 0.25 em diante é preciso o **pacote v4**; sem ele, os relógios animados mostram só a hora num fundo liso.

As configurações são mantidas. Se algo der errado, segure o botão por ~5 s ao ligar para abrir o **modo de recuperação**.

## Primeiro uso

1. Sem Wi-Fi salvo, o aparelho cria uma rede própria (o nome aparece na tela). Conecte nela e abra `192.168.4.1`.
2. Adicione o seu Wi-Fi e crie uma senha para o painel.
3. Ele reinicia e entra na sua rede. O endereço (`radar.local`) aparece na tela **Rede**.
4. Abra o painel e escolha idioma, local e as telas que quer ver.

## Painel web

![O painel web](docs/images/panel.png)

<img src="docs/images/panel_phone.png" alt="O painel no celular: entrada, início, telas e ajustes do relógio">

Quatro páginas: **Início** (imagem ao vivo, controles, tempo e o voo mais perto), **Telas** (ligar, arrastar para mudar a ordem e personalizar), **Ajustes** (com busca) e **Atualizar**. Esqueceu a senha? Segure o botão do aparelho por 10 s na tela Rede (ou no relógio): aparece um código para criar outra.

**Cada opção explicada: [guia de configurações](docs/SETTINGS.pt-BR.md).**

## Compilar

As instruções para compilar, o simulador e a organização das pastas estão no [README em inglês](README.md#build-from-source).

## Créditos e licença

Dados: adsb.fi / adsb.lol, adsbdb.com, RainViewer, Open-Meteo, Google Notícias, AwesomeAPI, RadioID.net e OpenStreetMap / CARTO. Imagens: Poly Haven (CC0) e NASA. Detalhes em [NOTICE](NOTICE.md). Sem ligação com a GeekMagic. Licença [MIT](LICENSE).
