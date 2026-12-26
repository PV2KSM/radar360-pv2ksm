#pragma once
#include <stdint.h>
// Tela Rede no visual realista: sinal do Wi-Fi com historico, endereco e nome; e os aparelhos da rede.
void netViewTick();                 // guarda o sinal a cada segundo
void netViewDraw();
void netViewDevices(int sel);
void gfxQrPage(const char *data, const char *title, const char *line);   // pagina clara com QR (relogio, noticias)
// Senha nova: codigo na tela e aviso enquanto segura o botao
void codeDraw(const char *code, uint32_t left);            // 6 numeros e os segundos restantes (de 300)
void codeHintDraw(uint32_t held, uint32_t total);
