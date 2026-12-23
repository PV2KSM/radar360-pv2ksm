#pragma once
// Tela da Lua: fase, iluminacao, nascer/por e proximas cheia/nova
#include <Arduino.h>

void moonDraw();
void moonOpen();
void moonLongPress();                   // foto <-> proximas fases
void moonDisc(int cx, int cy, int r, float age, bool sky = false);   // disco com a foto da Lua (tambem usado no ceu e no Natal)
uint32_t moonFrameMs();                 // estrelas cintilando
const char *moonPhaseName(float age);   // "Lua crescente", "Quarto minguante"...
