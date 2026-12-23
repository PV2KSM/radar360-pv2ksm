#pragma once
// Tela Rede no visual realista: sinal do Wi-Fi com historico, endereco e nome; e os aparelhos da rede.
void netViewTick();                 // guarda o sinal a cada segundo
void netViewDraw();
void netViewDevices(int sel);
void gfxQrPage(const char *data, const char *title, const char *line);   // pagina clara com QR (relogio, noticias)
