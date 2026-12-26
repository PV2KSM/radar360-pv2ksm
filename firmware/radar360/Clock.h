#pragma once
// Relogio com clima: realista (ceu acompanha o tempo), classico, anel 24 h, minimal, cockpit e simples.
#include <Arduino.h>

void clockDraw();
uint8_t clockStyle();       // relogio que esta valendo agora: o escolhido ou, na epoca, o da data
uint16_t clockDatePeriod(); // epoca de hoje (ano * 4 + 1 festa junina, 2 Natal, 3 Ano Novo) ou 0
bool clockCalls();          // virada do ano: a tela deve estar no relogio
uint32_t clockFrameMs();   // 0 = so redesenha a cada segundo
const char *clockStyleName(uint8_t s);
