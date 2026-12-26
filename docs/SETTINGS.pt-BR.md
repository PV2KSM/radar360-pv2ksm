[English](SETTINGS.md) · **Português** · [Español](SETTINGS.es.md)

# Guia de configurações

Tudo é feito no painel web: abra `http://radar.local` (ou o endereço da tela Rede). Tudo vale na hora; só o Wi-Fi e o nome na rede têm botão de salvar, porque reiniciam o aparelho. Procurando algo? Digite na busca de **Ajustes**.

![panel](images/panel.png)

## Relógio

Segure o botão no relógio para mostrar o QR code do painel.

| Opção | O que faz |
|---|---|
| **Estilo** | **Animados:** Terra, Buraco negro, Aurora, Fogueira, Válvulas Nixie, Palhetas, Engrenagens. **Foto e datas:** Céu, Ano Novo, Cronógrafo, Natal. **Clássicos:** Clássico, Anel 24 h, Minimal, Relógio de bolso, Simples. **Painel de avião:** Cockpit, Altímetro, Horizonte artificial, Bússola HSI. |
| **Modelo da hora** | Fina, Forte, Dois pesos, Clássica, Digital, Empilhada, Contorno, Por extenso, Ponteiros ou Anel. Vale para Céu, Natal, Ano Novo, Terra, Buraco negro, Aurora e Fogueira; os outros têm o próprio jeito de mostrar a hora. |
| **Cor da hora** | Cinco cores prontas, ou qualquer outra na roda de cores. |
| **Terra** | *Girando*: uma volta a cada 4 minutos, acelerada. *Parada sobre a sua cidade*: o dia e a noite como estão agora. |
| **Trocar sozinho nas datas** | Natal de 18 a 26/12, Ano Novo de 27/12 a 1/1 e festa junina de 12 a 29/6 (só em português e espanhol). Escolher outro relógio durante uma data dispensa aquela data; a próxima entra normalmente. |
| **Ver a virada do ano** | Mostra agora os 10 segundos finais e os fogos, por uns 35 s. Em 31/12, se o relógio de Ano Novo estiver valendo, o aparelho volta sozinho para ele pouco antes da meia-noite. |

## Voos

Segure o botão para a ficha do avião em destaque, com a rota (origem → destino). Um toque passa para o próximo; dois toques saem.

| Opção | O que faz |
|---|---|
| **Visual** | Painel de voo (bússola na borda) ou o sonar original com varredura. |
| **Raio** | 5 a 250 km em volta do centro. |
| **Atualizar a cada** | 5 a 120 s. |
| **Altitude mínima e máxima, máximo de aviões, tipos, aviões no solo** | O que aparece no radar. |
| **Fonte dos dados** | adsb.fi, adsb.lol ou as duas (recomendado). |
| **Mapa** | Escuro, claro, automático (claro de dia) ou sem mapa. |
| **Distância, altitude, velocidade** | nm/km/mi, pés/m, nós/km/h/mph. |
| **Centro do radar** | A sua localização ou um aeroporto pelo código ICAO (ex.: SBGR). |
| **Número do voo, altitude, modelo, rastro, anéis** | O que aparece junto de cada avião. |
| **Origem e destino** | Escreve a rota (`GRU>CNF`) junto dos voos de empresas. Vem desligado. O aparelho consulta um voo por vez no adsbdb.com, então as rotas vão aparecendo em alguns segundos. |
| **Ícone, cor, tamanho** | Silhueta do tipo ou seta; branco, por altitude, por categoria ou uma cor só; quatro tamanhos. |

## Radar de chuva e clima

Segure o botão para esconder o texto (radar de chuva) ou trocar °C e °F (clima).

| Opção | O que faz |
|---|---|
| **Alcance** | Região, estado, país ou continente. |
| **Quadros da animação, velocidade** | Quanto tempo de chuva aparece e em que ritmo. |
| **Mapa** | Escuro, claro, automático ou nenhum. |
| **Temperatura sobre o radar** | Nove visuais, do texto limpo ao termômetro e LCD retrô. |
| **Visual (agora, horas, dias)** | Foto do tempo de agora ou os desenhos originais. |
| **Local do clima** | Usar uma cidade diferente da do radar de voos. |

## Notícias, cotações, DMR, PC e o resto

| Opção | O que faz |
|---|---|
| **Notícias** | Assuntos do Google Notícias, uma busca ou o seu RSS/Atom. Tempo por manchete, atualização, sete visuais e plantão automático. Segure para o QR code da notícia. |
| **Cotações** | Moeda local, até 10 moedas ou criptos, três visuais. Segure para a lista completa. |
| **ID DMR** | Endereço de um hotspot **Pi-Star ou WPSD** na sua rede (ex.: `pi-star.local`, `wpsd.local` ou o IP). Nome e cidade vêm do RadioID.net. Sete visuais. Segure para a lista. |
| **PC** | Endereço de um PC com Windows e LibreHardwareMonitor, com *Remote Web Server* ligado (porta 8085, sem senha). |
| **Porta-retrato** | As fotos são cortadas no navegador. Tempo por foto, ordem aleatória, transição, relógio sobre a foto e avisos do clima. |
| **Horóscopo, Lua, Rede, Wi-Fi** | Signos e tema; foto da Lua ou anel do ciclo; visual de instrumento ou simples. |

## Página Ajustes

| Opção | O que faz |
|---|---|
| **Unidades** | °C ou °F, e vento em km/h, mph, m/s ou nós, em todas as telas. |
| **Idioma e hora** | English, Português ou Español; fuso (ou qualquer fuso POSIX), servidores NTP e segundos no relógio. |
| **Tela e brilho** | Brilho de dia e de noite com horário, rotação e troca automática de tela. |
| **Rotina** | Até 4 horários, cada um com as suas telas: por exemplo tempo e voos de manhã, só o relógio à noite. Fora dos horários aparecem todas as telas ligadas. Se dois horários se cruzam, vale o primeiro. |
| **Localização** | Busca por cidade ou toque no mapa. Usada por voos, clima e Lua. |
| **Wi-Fi** | Várias redes; o aparelho entra na mais forte. |
| **Mapas** | CARTO (precisa de chave grátis) ou OpenStreetMap (sem chave). |
| **Senha e acesso** | Usuário e senha do painel, sair de todos os aparelhos e o nome na rede (`radar.local`). **Troque a senha padrão.** |
| **Cópia de segurança** | Salva as configurações num arquivo. **Ele tem as senhas do Wi-Fi e do painel: nunca poste numa issue.** |
| **Aparência do painel** | Escuro ou claro, cor, cantos, tamanho do texto e imagem ao vivo, só naquele navegador. |
| **Desempenho** | Velocidade do processador, tela turbo (com teste de 20 s) e tempo de desenho por tela. |
| **Diagnóstico** | Memória, rede e o motivo dos últimos reinícios. |
| **Reiniciar e restaurar** | Reiniciar, modo recuperação e padrão de fábrica. A recuperação também abre segurando o botão por ~5 s ao ligar. |

## Entrar no painel

O primeiro acesso é `admin` / `radar360`. *Manter conectado* vale por um ano naquele navegador; sem isso, você sai ao fechar o navegador. A senha não é enviada na hora de entrar, mas o painel é HTTP simples: use na sua rede e não abra para a internet. Programas continuam podendo usar HTTP Digest.

**Esqueceu a senha?** Abra a tela Rede no aparelho e segure o botão por 10 segundos (sem a tela Rede, faça isso no relógio). Aparece um código de 6 números, válido por 5 minutos. Na página de entrada, toque em *Esqueci a senha* e digite o código com a senha nova.

## Página Atualizar

Escolha `radar360-vX.Y.Z-ota.bin` e, quando a versão pedir, `radar360-pack-vN.bin`, juntos ou separados. O painel reconhece cada um e envia na ordem certa.

Voltar ao [README](../README.pt-BR.md).
