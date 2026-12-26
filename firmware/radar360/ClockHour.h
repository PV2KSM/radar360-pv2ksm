#pragma once
// Modelos da hora: o mesmo relogio com outro jeito de mostrar o horario (numeros, por extenso, ponteiros, anel).
#include <Arduino.h>
#include <time.h>

enum HourModel : uint8_t { HM_THIN = 0, HM_BOLD, HM_DUO, HM_CLASSIC, HM_DIGITAL, HM_STACK, HM_OUTLINE, HM_WORDS, HM_HANDS, HM_RING, HM_COUNT };
enum HourSpot : uint8_t { HS_SKY = 0, HS_XMAS, HS_NEWYEAR, HS_EARTH, HS_HOLE, HS_AURORA, HS_FIRE, HS_COUNT };

void hourDraw(HourSpot spot, const struct tm &t, bool valid);   // desenha a hora no modelo e na cor escolhidos
int  hourSubY(int y, const struct tm &t);   // altura da linha de texto de baixo (ponteiros e anel usam a borda)
bool hourOnRim();                           // o modelo escolhido desenha na borda da tela
void hourWords(char *a, size_t na, char *b, size_t nb, int h, int m);   // "oito" / "e quarenta e cinco"
void hourTrim();                            // solta a memoria se nao estiver em uso
float hourSecond(const struct tm &t);       // segundos com fracao, para ponteiros que andam sem saltos

bool jpgEach(const char *name, int w, int h, void (*put)(void *ctx, int x, int y, const uint8_t *rgb), void *ctx);   // JPEG do pacote, ponto a ponto
// Folhas de numeros do pacote, em tons de cinza (tambem usadas na contagem do Ano Novo)
uint8_t *sheetGray(const char *name, int w, int h);   // decodifica na PSRAM; quem pediu libera com heap_caps_free
void sheetDigit(const uint8_t *sheet, int cell, int idx, float cx, float cy, float size, uint32_t color, uint8_t alpha);   // direto na tela, folhas de 120 px
