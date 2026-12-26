#pragma once
// Relogios com fundo animado: Ano Novo, Terra, buraco negro, aurora, fogueira, valvulas Nixie, palhetas e engrenagens.
#include <Arduino.h>
#include <time.h>
#include "Weather.h"

struct Now { struct tm t; bool valid; WxNow w; bool wx; };   // hora e clima do quadro

bool artIs(uint8_t style);
void artDraw(uint8_t style, const Now &n);
uint32_t artFrameMs(uint8_t style);
void artTrim();                       // solta a memoria do fundo quando ele nao esta em uso
void artDemo();                       // mostra a virada do ano agora (contagem e fogos, uns 35 s)
bool artDemoOn();
bool artNewYearNow(const struct tm &t);   // ultimos segundos de 31/12 e primeiros minutos de 1/1
